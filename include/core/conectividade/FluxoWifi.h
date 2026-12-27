#pragma once
#include "RedeWifi.h"
#include <core/interface/Acao.h>
#include <core/interface/Confirmacao.h>

namespace Wifi {
    // Navegação do módulo Wi-Fi. Não desenha nem acessa o hardware: "Servicos" fornece a busca, a
    // conexão, a rede lembrada e o campo de senha, e os testes usam uma versão simulada.
    // "atualizar" e "tratar" devolvem true quando a tela precisa ser redesenhada.
    template<class Servicos>
    class Fluxo {
    public:
        enum class Vista { Redes, Detalhes, Senha, Conectando, Conexao, Lembrar, Esquecer };
        enum Opcao : unsigned { NovaBusca, Desconectar, TotalOpcoes };
        static constexpr uint32_t intervaloSinalMs = 5000;

    private:
        using Acao = Menu::Acao;
        using Estado = Conexao::Estado;

        Servicos& servicos;
        bool visivel = false;
        bool iniciando = false;    // A busca ou a conexão começa na próxima atualização.
        bool comLembrada = false;  // A tentativa usa a senha da rede lembrada.
        bool estavaConectada = false;
        Vista tela = Vista::Redes;
        EstadoBusca busca = EstadoBusca::Falha;
        unsigned foco = 0, focoConexao = NovaBusca;
        uint32_t ultimoSinal = 0;
        const char* mensagem = nullptr;
        Menu::EscolhaConfirmacao escolha;

        void buscar() {
            tela = Vista::Redes;
            foco = 0;
            iniciando = true;
            busca = EstadoBusca::Buscando;
        }

        void mostrarConexao(uint32_t agora) {
            tela = Vista::Conexao;
            focoConexao = NovaBusca;
            ultimoSinal = agora;
            estavaConectada = conectada();
        }

        void mostrarDetalhes(const char* aviso = nullptr) {
            servicos.limparSenha();
            tela = Vista::Detalhes;
            mensagem = aviso;
        }

        void pedirSenha(const char* aviso = nullptr) {
            servicos.abrirSenha();
            tela = Vista::Senha;
            mensagem = aviso;
        }

        void perguntar(Vista pergunta) {
            tela = pergunta;
            mensagem = nullptr;
            escolha = Menu::EscolhaConfirmacao();
        }

        void conectar(bool usarLembrada) {
            comLembrada = usarLembrada;
            tela = Vista::Conectando;
            iniciando = true;
        }

        bool atualizarBusca() {
            if (busca != EstadoBusca::Buscando) return false;
            if (iniciando) {
                // O fim de uma conexão pode desligar o rádio, então a busca espera.
                if (servicos.estado() == Estado::Encerrando) return false;
                iniciando = false;
                if (!servicos.iniciarBusca()) busca = EstadoBusca::Falha;
            } else busca = servicos.atualizarBusca();
            return busca != EstadoBusca::Buscando;
        }

        bool iniciarConexao(Estado estado) {
            if (estado == Estado::Conectada) servicos.desconectar();
            if (estado != Estado::Parada) return false;
            iniciando = false;
            if (!comLembrada) {
                servicos.conectar(escolhida());
                servicos.limparSenha();
                return false;
            }
            if (servicos.conectarLembrada(escolhida())) return false;
            pedirSenha("Falha ao ler a senha lembrada");
            return true;
        }

        bool atualizarConexao(uint32_t agora) {
            const auto estado = servicos.estado();
            if (iniciando) return iniciarConexao(estado);
            if (estado == Estado::Conectada) {
                if (comLembrada || !pedeSenha(escolhida().autenticacao)) mostrarConexao(agora);
                else perguntar(Vista::Lembrar);
                return true;
            }
            if (estado != Estado::Parada) return false;
            const auto falha = servicos.falha();
            if (falha == Falha::SenhaRecusada) pedirSenha(descrever(falha));
            else mostrarDetalhes(falha == Falha::Nenhuma ? nullptr : descrever(falha));
            return true;
        }

        bool atualizarSinal(uint32_t agora) {
            const bool atual = conectada();
            if (atual == estavaConectada && (!atual || agora - ultimoSinal < intervaloSinalMs)) return false;
            if (!atual) focoConexao = NovaBusca;
            estavaConectada = atual;
            ultimoSinal = agora;
            return true;
        }

        bool tratarRedes(Acao acao) {
            if (acao == Acao::Voltar) {
                fechar();
                return true;
            }
            if (busca == EstadoBusca::Buscando) return false;
            if (acao == Acao::Confirmar) {
                if (!foco) buscar();
                else if (emEsquecer(foco)) perguntar(Vista::Esquecer);
                else mostrarDetalhes();
                return true;
            }
            const unsigned total = totalLinhas();
            if ((acao != Acao::Cima && acao != Acao::Baixo) || total == 1) return false;
            foco = (foco + (acao == Acao::Baixo ? 1 : total - 1)) % total;
            return true;
        }

        bool tratarDetalhes(Acao acao, uint32_t agora) {
            if (acao == Acao::Voltar) {
                tela = Vista::Redes;
                return true;
            }
            const auto& rede = escolhida();
            if (acao != Acao::Confirmar || incompatibilidade(rede.autenticacao)) return false;
            if (servicos.conectadaA(rede)) mostrarConexao(agora);
            else if (lembrada(rede)) conectar(true);
            else if (pedeSenha(rede.autenticacao)) pedirSenha();
            else conectar(false);
            return true;
        }

        bool tratarConexao(Acao acao) {
            if (acao == Acao::Voltar) {
                fechar();
                return true;
            }
            if (acao == Acao::Confirmar) {
                if (focoConexao == Desconectar) servicos.desconectar();
                buscar();
                return true;
            }
            if (!conectada() || (acao != Acao::Cima && acao != Acao::Baixo)) return false;
            focoConexao = (focoConexao + 1) % TotalOpcoes;
            return true;
        }

        bool tratarPergunta(Acao acao, uint32_t agora) {
            using Resposta = Menu::EscolhaConfirmacao::Resultado;
            const bool lembrar = tela == Vista::Lembrar;
            const auto resposta = escolha.aplicar(acao);
            if (resposta == Resposta::Aguardar) return acao == Acao::Esquerda || acao == Acao::Direita;
            if (resposta == Resposta::Confirmar && !(lembrar ? servicos.lembrar() : servicos.esquecer())) {
                mensagem = "Falha ao gravar. Tente de novo";
                return true;
            }
            if (lembrar) mostrarConexao(agora);
            else {
                tela = Vista::Redes;
                // A linha de esquecer some depois da confirmação.
                if (foco >= totalLinhas()) foco = 0;
            }
            return true;
        }

    public:
        explicit Fluxo(Servicos& servicos) : servicos(servicos) {}

        bool aberta() const { return visivel; }
        Vista vista() const { return tela; }
        bool buscando() const { return tela == Vista::Redes && busca == EstadoBusca::Buscando; }
        bool esperando() const { return buscando() || tela == Vista::Conectando; }
        bool digitando() const { return visivel && tela == Vista::Senha; }
        bool buscaFalhou() const { return busca == EstadoBusca::Falha; }
        unsigned linha() const { return foco; }
        unsigned opcao() const { return focoConexao; }
        bool confirma() const { return escolha.selecionado; }
        const char* aviso() const { return mensagem; }

        bool conectada() const { return servicos.estado() == Estado::Conectada; }
        bool haLembrada() const { return !servicos.nomeLembrado().empty(); }
        bool lembrada(const Rede& rede) const { return mesmaRede(servicos.nomeLembrado(), rede); }
        // Só vale com o foco em uma rede.
        const Rede& escolhida() const { return servicos.redes()[foco - 1]; }
        // Nova busca, as redes e, se houver uma lembrada, a opção de esquecer no fim.
        unsigned totalLinhas() const { return unsigned(servicos.redes().size()) + 1 + haLembrada(); }
        bool emEsquecer(unsigned indice) const { return haLembrada() && indice + 1 == totalLinhas(); }

        void abrir(uint32_t agora) {
            visivel = true;
            servicos.carregarLembrada();
            if (conectada()) mostrarConexao(agora);
            else buscar();
        }

        void fechar() {
            if (!visivel) return;
            servicos.limparSenha();
            servicos.fecharBusca();
            visivel = false;
        }

        // O bloqueio descarta a senha em digitação.
        void suspender() {
            if (digitando()) mostrarDetalhes();
        }

        bool atualizar(uint32_t agora) {
            if (!visivel) return false;
            switch (tela) {
                case Vista::Redes: return atualizarBusca();
                case Vista::Conectando: return atualizarConexao(agora);
                case Vista::Conexao: return atualizarSinal(agora);
                case Vista::Lembrar:
                    if (conectada()) return false;
                    mostrarConexao(agora);
                    return true;
                default: return false;
            }
        }

        bool tratar(Acao acao, uint32_t agora) {
            switch (tela) {
                case Vista::Redes: return tratarRedes(acao);
                case Vista::Detalhes: return tratarDetalhes(acao, agora);
                case Vista::Conexao: return tratarConexao(acao);
                case Vista::Lembrar:
                case Vista::Esquecer: return tratarPergunta(acao, agora);
                case Vista::Conectando:
                    if (acao != Acao::Voltar) return false;
                    servicos.desconectar();
                    mostrarDetalhes();
                    return true;
                default: return false;
            }
        }

        // Respostas do campo de senha.
        void cancelarSenha() { mostrarDetalhes(); }
        void avisarSenha(const char* aviso) { mensagem = aviso; }
        bool confirmarSenha(const char* senha) {
            if (senhaValida(senha)) conectar(false);
            else mensagem = "Use de 8 a 63 caracteres";
            return tela == Vista::Conectando;
        }
    };
}
