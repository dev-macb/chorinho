#include "RedesWifi.h"
#include "services/conectividade/BuscaWifi.h"
#include "services/conectividade/ConexaoWifi.h"
#include "services/conectividade/RedeSalva.h"
#include "ui/componentes/CampoTexto.h"
#include "ui/componentes/Confirmacao.h"
#include "ui/componentes/IndicadorEspera.h"
#include "ui/componentes/Lista.h"
#include <core/interface/Confirmacao.h>
#include <core/interface/Utf8.h>
#include <cstdio>

namespace RedesWifi {
    using namespace Menu;
    using EstadoBusca = BuscaWifi::Estado;
    using EstadoConexao = ConexaoWifi::Estado;
    using Campo = CampoTexto<Wifi::maximoSenha>;
    enum class Vista { Redes, Detalhes, Senha, Conectando, Conexao, Lembrar, Esquecer };
    enum OpcaoConexao : unsigned { NovaBusca, Desconectar, TotalOpcoes };

    constexpr uint32_t intervaloSinalMs = 5000;
    static bool visivel;
    static Vista vista;
    static bool iniciando;  // A busca ou a conexão começa na próxima atualização.
    static bool comLembrada;  // A tentativa usa a senha da rede lembrada.
    static unsigned linha, opcao;
    static EstadoBusca busca;
    static const char* aviso;
    static uint32_t ultimoSinal;
    static EscolhaConfirmacao confirmacao;
    static Campo campo;
    static IndicadorEspera indicador;

    static const Wifi::Rede& escolhida() { return BuscaWifi::resultados()[linha - 1]; }
    static bool haLembrada() { return !RedeSalva::nome().empty(); }
    // Nova busca, as redes e, se houver uma lembrada, a opção de esquecer no fim.
    static unsigned totalLinhas() { return BuscaWifi::resultados().size() + 1 + haLembrada(); }
    static bool emEsquecer(unsigned i) { return haLembrada() && i + 1 == totalLinhas(); }
    static bool conectada() { return ConexaoWifi::estado() == EstadoConexao::Conectada; }

    static void buscar() {
        vista = Vista::Redes;
        linha = 0;
        iniciando = true;
        busca = EstadoBusca::Buscando;
    }

    static void mostrarConexao() {
        vista = Vista::Conexao;
        opcao = NovaBusca;
        ultimoSinal = millis();
    }

    static void perguntar(Vista pergunta) {
        vista = pergunta;
        aviso = nullptr;
        confirmacao = {};
    }

    static void conectar(bool usarLembrada) {
        comLembrada = usarLembrada;
        vista = Vista::Conectando;
        iniciando = true;
    }

    static void pedirSenha(const char* motivo) {
        vista = Vista::Senha;
        aviso = motivo;
        campo.entrada.limpar();
        campo.abrir("", true);
    }

    bool aberta() { return visivel; }

    void abrir() {
        visivel = true;
        RedeSalva::carregar();
        if (conectada()) mostrarConexao();
        else buscar();
    }

    void fechar() {
        if (!visivel) return;
        indicador.finalizar();
        campo.entrada.limpar();
        BuscaWifi::fechar();
        visivel = false;
    }

    void ocultar() { indicador.finalizar(); }

    void suspender() {
        if (vista != Vista::Senha) return;
        campo.entrada.limpar();
        aviso = nullptr;
        vista = Vista::Detalhes;
    }

    void retomar() { campo.sincronizar(); }
    bool digitando() { return vista == Vista::Senha; }

    static bool atualizarBusca() {
        if (busca != EstadoBusca::Buscando) return false;
        if (iniciando) {
            // O fim de uma conexão pode desligar o rádio, então a busca espera.
            if (ConexaoWifi::estado() == EstadoConexao::Encerrando) return false;
            iniciando = false;
            if (!BuscaWifi::iniciar()) busca = EstadoBusca::Falha;
        } else busca = BuscaWifi::atualizar();
        return busca != EstadoBusca::Buscando;
    }

    static bool atualizarConexao() {
        const auto estado = ConexaoWifi::estado();
        if (iniciando) {
            if (estado == EstadoConexao::Conectada) ConexaoWifi::desconectar();
            if (estado != EstadoConexao::Parada) return false;
            iniciando = false;
            if (!comLembrada) ConexaoWifi::conectar(escolhida(), campo.entrada.texto());
            campo.entrada.limpar();
            if (!comLembrada || ConexaoWifi::conectarLembrada(escolhida())) return false;
            pedirSenha("Falha ao ler a senha lembrada");
            return true;
        }
        if (estado == EstadoConexao::Conectada) {
            if (comLembrada || !Wifi::pedeSenha(escolhida().autenticacao)) mostrarConexao();
            else perguntar(Vista::Lembrar);
            return true;
        }
        if (estado != EstadoConexao::Parada) return false;
        const auto falha = ConexaoWifi::falha();
        if (falha == Wifi::Falha::SenhaRecusada) pedirSenha(Wifi::descrever(falha));
        else {
            aviso = Wifi::descrever(falha);
            vista = Vista::Detalhes;
        }
        return true;
    }

    static bool atualizarSinal() {
        static bool antes;
        const bool agora = conectada();
        const bool mudou = antes != agora;
        antes = agora;
        if (!mudou && (!agora || millis() - ultimoSinal < intervaloSinalMs)) return false;
        ultimoSinal = millis();
        return true;
    }

    bool atualizar(bool primeiroPlano) {
        if (!visivel) return false;
        const bool esperando = vista == Vista::Conectando ||
                               (vista == Vista::Redes && busca == EstadoBusca::Buscando);
        if (esperando && primeiroPlano) indicador.atualizar();
        switch (vista) {
            case Vista::Redes: return atualizarBusca();
            case Vista::Conectando: return atualizarConexao();
            case Vista::Conexao: return atualizarSinal();
            case Vista::Lembrar:
                if (conectada()) return false;
                mostrarConexao();
                return true;
            default: return false;
        }
    }

    static bool tratarRedes(Acao acao) {
        if (acao == Acao::Voltar) {
            fechar();
            return true;
        }
        if (busca == EstadoBusca::Buscando) return false;
        if (acao == Acao::Confirmar) {
            if (!linha) buscar();
            else if (emEsquecer(linha)) perguntar(Vista::Esquecer);
            else {
                aviso = nullptr;
                vista = Vista::Detalhes;
            }
            return true;
        }
        if (acao != Acao::Cima && acao != Acao::Baixo) return false;
        const unsigned total = totalLinhas();
        if (total == 1) return false;
        linha = (linha + (acao == Acao::Baixo ? 1 : total - 1)) % total;
        return true;
    }

    static bool tratarDetalhes(Acao acao) {
        if (acao == Acao::Voltar) {
            vista = Vista::Redes;
            return true;
        }
        const auto& rede = escolhida();
        if (acao != Acao::Confirmar || Wifi::incompatibilidade(rede.autenticacao)) return false;
        if (ConexaoWifi::conectadaA(rede)) mostrarConexao();
        else if (RedeSalva::lembrada(rede)) conectar(true);
        else if (Wifi::pedeSenha(rede.autenticacao)) pedirSenha(nullptr);
        else conectar(false);
        return true;
    }

    static bool tratarConexao(Acao acao) {
        if (acao == Acao::Voltar) {
            fechar();
            return true;
        }
        if (acao == Acao::Confirmar) {
            if (opcao == Desconectar) ConexaoWifi::desconectar();
            buscar();
            return true;
        }
        if (!conectada() || (acao != Acao::Cima && acao != Acao::Baixo)) return false;
        opcao = (opcao + 1) % TotalOpcoes;
        return true;
    }

    static bool tratarPergunta(Acao acao) {
        using Resposta = EscolhaConfirmacao::Resultado;
        const bool lembrar = vista == Vista::Lembrar;
        const auto resposta = confirmacao.aplicar(acao);
        if (resposta == Resposta::Aguardar) return acao == Acao::Esquerda || acao == Acao::Direita;
        if (resposta == Resposta::Confirmar && !(lembrar ? ConexaoWifi::lembrar() : RedeSalva::esquecer())) {
            aviso = "Falha ao gravar. Tente de novo";
            return true;
        }
        if (lembrar) mostrarConexao();
        else {
            vista = Vista::Redes;
            // A linha de esquecer some depois da confirmação.
            if (linha >= totalLinhas()) linha = 0;
        }
        return true;
    }

    bool tratar(Acao acao) {
        switch (vista) {
            case Vista::Redes: return tratarRedes(acao);
            case Vista::Detalhes: return tratarDetalhes(acao);
            case Vista::Conexao: return tratarConexao(acao);
            case Vista::Lembrar:
            case Vista::Esquecer: return tratarPergunta(acao);
            case Vista::Conectando:
                if (acao != Acao::Voltar) return false;
                ConexaoWifi::desconectar();
                campo.entrada.limpar();
                aviso = nullptr;
                vista = Vista::Detalhes;
                return true;
            default: return false;
        }
    }

    static void desenharCampo() {
        campo.desenhar(51);
        centralizar(aviso ? aviso : "Tab: mostrar / ocultar", 91, aviso ? Tema::perigo : Tema::secundario);
    }

    bool editar() {
        if (vista != Vista::Senha) return false;
        switch (campo.ler()) {
            case Campo::Nenhum: return false;
            case Campo::Limite: aviso = "Use no máximo 63 caracteres"; break;
            case Campo::Alterado: aviso = nullptr; break;
            case Campo::Cancelar:
                campo.entrada.limpar();
                aviso = nullptr;
                vista = Vista::Detalhes;
                return true;
            case Campo::Confirmar:
                if (Wifi::senhaValida(campo.entrada.texto())) {
                    conectar(false);
                    return true;
                }
                aviso = "Use de 8 a 63 caracteres";
                break;
        }
        UI_PARCIAL();
        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        limparFaixa(51, Layout::Campo::altura);
        limparFaixa(91, 14);
        desenharCampo();
        tela.endWrite();
        return false;
    }

    static void desenharEspera(const char* mensagem) {
        cabecalho("Wi-Fi");
        indicador.desenhar();
        centralizar(mensagem, 100, Tema::texto);
        dica("Esc: cancelar");
    }

    static void desenharDetalhes() {
        const auto& rede = escolhida();
        cabecalho("Rede Wi-Fi");
        centralizar(Utf8::legivel(rede.nome).c_str(), 30, Tema::titulo, Layout::Fonte::destaque);
        char texto[32];
        snprintf(texto, sizeof texto, "%d dBm   Canal %u", rede.rssi, rede.canal);
        centralizar(texto, 58, Tema::texto);
        centralizar(Wifi::descrever(rede.autenticacao), 78, Tema::secundario);
        const char* incompatibilidade = Wifi::incompatibilidade(rede.autenticacao);
        if (incompatibilidade || aviso) centralizar(incompatibilidade ? incompatibilidade : aviso, 98, Tema::perigo);
        else if (RedeSalva::lembrada(rede)) centralizar("Rede lembrada", 98, Tema::ativo);
        dica(incompatibilidade ? "Esc: voltar à lista" :
             ConexaoWifi::conectadaA(rede) ? "Enter: ver conexão   Esc: voltar" :
             Wifi::pedeSenha(rede.autenticacao) && !RedeSalva::lembrada(rede) ? "Enter: digitar a senha   Esc: voltar" :
             "Enter: conectar   Esc: voltar");
    }

    static void desenharConexao() {
        cabecalho("Conexão Wi-Fi");
        if (!conectada()) {
            const char* motivo = Wifi::descrever(ConexaoWifi::falha());
            opcao = NovaBusca;
            centralizar(*motivo ? motivo : "Desconectado", 56, Tema::texto, Layout::Fonte::destaque);
            dica("Enter: buscar redes   Esc: voltar");
            return;
        }
        centralizar(Utf8::legivel(ConexaoWifi::nome()).c_str(), 26, Tema::titulo, Layout::Fonte::destaque);
        char texto[40];
        snprintf(texto, sizeof texto, "%s   %d dBm", ConexaoWifi::ip().c_str(), ConexaoWifi::sinal());
        centralizar(texto, 50, Tema::texto);
        linhaLista(2, opcao == NovaBusca, Icones::Wifi, "Buscar redes");
        linhaLista(3, opcao == Desconectar, Icones::Voltar, "Desconectar");
        dica(opcao == Desconectar ? "Enter: desconectar   Esc: voltar" : "Enter: buscar redes   Esc: voltar");
    }

    static void desenharPergunta() {
        cabecalho("Wi-Fi");
        const bool sim = confirmacao.selecionado;
        if (vista == Vista::Esquecer) {
            const auto nome = Utf8::legivel(RedeSalva::nome());
            confirmar("Esquecer esta rede?", aviso ? aviso : nome.c_str(), "Esquecer", sim, true);
            return;
        }
        const char* detalhe = !haLembrada() ? "A senha fica gravada sem cifra" :
                              RedeSalva::nome() == ConexaoWifi::nome() ? "Atualiza a senha gravada" :
                              "Substitui a rede lembrada";
        confirmar("Lembrar esta rede?", aviso ? aviso : detalhe, "Lembrar", sim);
    }

    static void desenharRedes() {
        const auto& redes = BuscaWifi::resultados();
        const char* mensagem = busca == EstadoBusca::Falha ? "Falha na busca" : "Nenhuma rede encontrada";
        if (redes.empty() && !haLembrada()) {
            cabecalho("Wi-Fi");
            centralizar(mensagem, 56, Tema::texto, Layout::Fonte::destaque);
            dica("Enter: buscar novamente   Esc: voltar");
            return;
        }
        char titulo[32];
        if (redes.empty()) snprintf(titulo, sizeof titulo, "%s", mensagem);
        else snprintf(titulo, sizeof titulo, "Redes Wi-Fi (%u%s)", unsigned(redes.size()),
                 redes.size() == Wifi::limiteRedes ? " máx." : "");
        cabecalho(titulo);
        const unsigned total = totalLinhas();
        const unsigned inicio = inicioLista(linha);
        for (unsigned i = inicio; i < total && i < inicio + linhasVisiveis; ++i) {
            if (!i) {
                linhaLista(0, !linha, Icones::Wifi, "Nova busca");
                continue;
            }
            if (emEsquecer(i)) {
                linhaLista(i - inicio, linha == i, Icones::Excluir, "Esquecer rede lembrada");
                continue;
            }
            const auto& rede = redes[i - 1];
            const bool atual = ConexaoWifi::conectadaA(rede);
            char sinal[16];
            snprintf(sinal, sizeof sinal, "%d dBm", rede.rssi);
            linhaLista(i - inicio, linha == i, Icones::Wifi, Utf8::legivel(rede.nome).c_str(),
                       atual ? "Conectada" : sinal, atual);
        }
        rolagemLista(inicio, total);
        dica(emEsquecer(linha) ? "Enter: esquecer   Esc: voltar" :
             linha ? "Enter: detalhes   Esc: voltar" : "Enter: buscar novamente   Esc: voltar");
    }

    void desenhar() {
        UI_TELA("redes_wifi");
        const bool buscando = vista == Vista::Redes && busca == EstadoBusca::Buscando;
        if (buscando || vista == Vista::Conectando) {
            desenharEspera(buscando ? "Buscando redes..." : "Conectando...");
            return;
        }
        indicador.finalizar();
        switch (vista) {
            case Vista::Detalhes: desenharDetalhes(); break;
            case Vista::Conexao: desenharConexao(); break;
            case Vista::Lembrar:
            case Vista::Esquecer: desenharPergunta(); break;
            case Vista::Senha:
                cabecalho("Senha da rede");
                desenharCampo();
                dica("Enter: conectar   Esc: cancelar");
                break;
            default: desenharRedes(); break;
        }
    }
}
