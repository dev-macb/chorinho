#include "ui/Desempenho.h"
#include "Explorador.h"
#include "VistaExplorador.h"
#include "Visualizador.h"
#include "config/Preferencias.h"
#include "services/audio/Reprodutor.h"
#include "services/armazenamento/TarefaSD.h"
#include <core/armazenamento/ControleSD.h>

namespace Explorador {
    using namespace Menu;
    using Cartao::Operacao;

    static Cartao::Acoes acoes;
    static Cartao::Transferencia transferencia;
    static CampoTexto<255> campo;
    static const char* avisoExclusao = nullptr;
    static const char* avisoNome = nullptr;
    static Interno::Consulta interno;
    static Tela tela = Tela::Fechada;
    static Modo modo = Modo::Arquivos;
    static bool afetaOrigem = false;
    static uint32_t consulta;
    static Cartao::Metadados arquivo;
    static unsigned paginaNome;
    static Cartao::Confirmacao confirmacao;
    static uint32_t inicioDica;
    static bool mostrarLeiturasScripts;

    static Vista vista() {
        return {tela, modo, Cartao::dados(), acoes, transferencia, interno, arquivo, campo,
                avisoNome, avisoExclusao, paginaNome, confirmacao.selecionado, inicioDica,
                modo == Modo::Scripts && !mostrarLeiturasScripts};
    }

    bool aberto() { return tela != Tela::Fechada; }

    static void falha() {
        Reprodutor::parar();
        transferencia.limpar();
        Visualizador::liberar();
        Cartao::fechar();
        tela = Tela::Erro;
    }

    static Cartao::TarefaSD tarefa;
    static Tela destinoLeitura;

    static bool iniciarLeitura(bool (*executar)(), Tela destino, Operacao op = Operacao::Ler) {
        if (tarefa.ocupada()) return false;
        if (!tarefa.iniciar(op, executar, millis())) {
            falha();
            return true;
        }
        destinoLeitura = destino;
        tela = Tela::Lendo;
        return tarefa.estado().exibir() || (modo == Modo::Scripts && mostrarLeiturasScripts);
    }

    void desenhar() {
#ifdef CHORINHO_MEDIR_UI
        static const char* const telas[] = {
            "fechada", "leitura_sd", "erro_sd", "confirmar_formato", "formatado", "erro_formato",
            "resumo_sd", "arquivos", "acoes_sd", "editar_nome", "aviso_copia", "confirmar_exclusao",
            "erro_exclusao", "detalhes", "previa", "reprodutor", "interno"
        };
        static_assert(sizeof telas / sizeof *telas == unsigned(Tela::Interno) + 1, "Telas do explorador");
        if (tela == Tela::Lista && modo != Modo::Arquivos)
            UI_TELA(modo == Modo::Audio ? "lista_audio" : "lista_scripts");
        else if (tela == Tela::Lendo && tarefa.estado().operacao() == Operacao::Transferir)
            UI_TELA("transferencia_sd");
        else UI_TELA(telas[unsigned(tela)]);
#endif
        if (tela != Tela::Lendo) return vista().desenhar();
        const auto& ciclo = tarefa.estado();
        IndicadorSD::desenhar(modo, ciclo.operacao(), transferencia.mover,
                              transferencia.progresso.load(), ciclo.decorrido(millis()));
    }

    bool simulando() { return Visualizador::simulando(); }
    void pararSimulacao() { Visualizador::pararSimulacao(); }

    void abrirAudio() {
        modo = Modo::Audio;
        transferencia.limpar();
        iniciarLeitura(Cartao::montarAudio, Tela::Lista, Operacao::Montar);
    }

    void abrirScripts(bool mostrarLeituras) {
        modo = Modo::Scripts;
        mostrarLeiturasScripts = mostrarLeituras;
        transferencia.limpar();
        iniciarLeitura(Cartao::montarScripts, Tela::Lista, Operacao::Montar);
    }

    void abrirFormatacao() {
        modo = Modo::Formatacao;
        confirmacao = {};
        transferencia.limpar();
        iniciarLeitura(Cartao::montar, Tela::ConfirmarFormato, Operacao::Montar);
    }

    void abrir() {
        modo = Modo::Arquivos;
        transferencia.limpar();
        iniciarLeitura(Cartao::montar, Tela::Resumo, Operacao::Montar);
    }

    static bool colar() { return Cartao::colar(transferencia); }

    static bool iniciarColagem() {
        transferencia.iniciar();
        return iniciarLeitura(colar, Tela::Lista, Operacao::Transferir);
    }

    static void editarNome(const char* nome, bool arquivo) {
        campo.abrir(nome);
        const char* ponto = strrchr(nome, '.');
        if (arquivo && ponto && ponto != nome)
            while (campo.entrada.cursor() > size_t(ponto - nome)) campo.entrada.esquerda();
        avisoNome = nullptr;
        tela = Tela::Nome;
    }

    static bool excluir() {
        const auto& sd = Cartao::dados();
        afetaOrigem = transferencia.afetada(sd.pasta.caminho, sd.atual().nome);
        return Cartao::excluir(avisoExclusao);
    }

    static bool gravarNome() {
        const auto& sd = Cartao::dados();
        afetaOrigem = acoes.atual() == Cartao::Acoes::Renomear &&
                      strcmp(campo.entrada.texto(), sd.atual().nome) &&
                      transferencia.afetada(sd.pasta.caminho, sd.atual().nome);
        return Cartao::gravarNome(campo.entrada.texto(), acoes.atual() == Cartao::Acoes::NovaPasta, avisoNome);
    }

    bool editando() { return tela == Tela::Nome; }

    bool editar() {
        using Campo = CampoTexto<255>;
        switch (campo.ler()) {
            case Campo::Nenhum: return false;
            case Campo::Cancelar: tela = Tela::Acoes; break;
            case Campo::Limite: avisoNome = "Nome muito longo"; break;
            case Campo::Alterado: avisoNome = nullptr; break;
            case Campo::Confirmar:
                avisoNome = nullptr;
                if (acoes.atual() == Cartao::Acoes::Colar) {
                    avisoNome = Cartao::erroNome(campo.entrada.texto(), Cartao::dados().pasta, false);
                    if (avisoNome) break;
                    strcpy(transferencia.nome, campo.entrada.texto());
                    return iniciarColagem();
                }
                return iniciarLeitura(gravarNome, Tela::Lista, Operacao::SalvarNome);
        }
        if (tela != Tela::Nome) return true;
        vista().atualizarNome();
        return false;
    }

    static void concluirLeitura(Operacao op) {
        tela = destinoLeitura;
        if (op == Operacao::Transferir) {
            using T = Cartao::Transferencia;
            if (transferencia.resultado == T::Conflito) {
                editarNome(transferencia.nome, true);
                avisoNome = "Nome em uso. Escolha outro.";
            } else if (transferencia.resultado != T::Sucesso) tela = Tela::AvisoTransferencia;
        } else if (op == Operacao::SalvarNome) {
            if (avisoNome) tela = Tela::Nome;
            else if (afetaOrigem) transferencia.limpar();
        } else if (op == Operacao::Excluir) {
            if (avisoExclusao) tela = Tela::ErroExclusao;
            else if (afetaOrigem) transferencia.limpar();
        }
        consulta = millis();
    }

    static bool atualizarLeitura(bool visivel) {
        using Cartao::Situacao;
        const auto agora = millis();
        const auto op = tarefa.estado().operacao();
        const auto tempo = tarefa.estado().decorrido(agora);
        if (visivel && op == Operacao::Transferir &&
            IndicadorSD::aguardarTransferencia(tempo, transferencia.mover, transferencia.progresso.load()))
            return false;

        const auto resultado = tarefa.consultar(agora, Config::atual().leituraMs);
        if (resultado == Situacao::Exibir) return modo != Modo::Scripts || !mostrarLeiturasScripts;
        if (resultado == Situacao::Aguardar) {
            if (visivel && op != Operacao::Transferir) IndicadorSD::animar(tempo);
            return false;
        }
        IndicadorSD::finalizar();
        if (resultado == Situacao::Cancelada) {
            Visualizador::liberar();
            Cartao::fechar();
            tela = Tela::Fechada;
        } else if (resultado == Situacao::Sucesso) concluirLeitura(op);
        else {
            falha();
            if (op == Operacao::Formatar) tela = Tela::ErroFormato;
        }
        return true;
    }

    void abrirInterno() {
        modo = Modo::Arquivos;
        interno = Interno::consultar();
        tela = Tela::Interno;
    }

    bool verificar(bool visivel) {
        if (tela == Tela::Lendo) return atualizarLeitura(visivel);
        if (tela == Tela::Audio && Reprodutor::atualizar()) {
            if (!Reprodutor::tocando() || Reprodutor::erro()) return true;
            if (visivel) vista().atualizarAudio();
        }
        if (tela == Tela::Previa && Visualizador::atualizarSimulacao(visivel)) return true;
        if (tela == Tela::Interno || tela == Tela::ErroFormato) return false;
        if (visivel && (tela == Tela::Acoes || tela == Tela::ConfirmarExclusao)) vista().atualizarDica();
        if (!aberto() || tela == Tela::Erro || millis() - consulta < 2000) return false;
        consulta = millis();
        if (Cartao::presente()) return false;
        falha();
        return true;
    }

    static bool tratarLista(Acao acao) {
        const auto& sd = Cartao::dados();
        const auto comando = navegarLista(modo, acao, sd.pasta, sd.mais,
                                          sd.atual().diretorio, transferencia.pendente());
        switch (comando) {
            case Comando::Ignorar: return false;
            case Comando::Fechar:
                Cartao::fechar();
                tela = Tela::Fechada;
                break;
            case Comando::Resumo: tela = Tela::Resumo; break;
            case Comando::Subir: return iniciarLeitura(Cartao::subir, Tela::Lista);
            case Comando::Mover: {
                const auto antes = sd.pasta.indice();
                if (!Cartao::mover(acao == Acao::Baixo)) {
                    falha();
                    return true;
                }
                return sd.pasta.indice() != antes && vista().atualizarSelecao(antes);
            }
            case Comando::MudarPagina:
                if (acao == Acao::Baixo)
                    return iniciarLeitura([] { return Cartao::mover(true); }, Tela::Lista);
                return iniciarLeitura([] { return Cartao::mover(false); }, Tela::Lista);
            case Comando::Entrar:
                return iniciarLeitura([] { return Cartao::presente() && Cartao::entrar(); }, Tela::Lista);
            case Comando::VerArquivo:
                paginaNome = 0;
                return iniciarLeitura([] { return Cartao::presente() && Cartao::metadados(arquivo); }, Tela::Arquivo);
            case Comando::Reproduzir:
                tela = Tela::Audio;
                Reprodutor::iniciar();
                break;
            case Comando::VerScript:
                return iniciarLeitura([] {
                    if (!Cartao::metadados(arquivo)) return false;
                    Visualizador::iniciar(arquivo.bytes, true);
                    return Visualizador::carregar();
                }, Tela::Previa);
            case Comando::AbrirAcoes:
                acoes.abrir(sd.pasta.linha != 0);
                tela = Tela::Acoes;
                break;
            case Comando::LimparTransferencia: transferencia.limpar(); break;
        }
        return true;
    }

    static bool tratarPrevia(Acao acao) {
        const auto comando = navegarPrevia(modo, acao, simulando());
        switch (comando) {
            case Previa::Ignorar: return false;
            case Previa::Iniciar: Visualizador::iniciarSimulacao(); break;
            case Previa::Parar: pararSimulacao(); break;
            case Previa::Lista:
            case Previa::Arquivo:
                Visualizador::liberar();
                tela = comando == Previa::Lista ? Tela::Lista : Tela::Arquivo;
                break;
            case Previa::Anterior:
            case Previa::Proxima:
                if (!Visualizador::mover(comando == Previa::Proxima)) return false;
                return iniciarLeitura(Visualizador::carregar, Tela::Previa);
        }
        return true;
    }

    static bool tratarAcoes(Acao acao) {
        const auto& sd = Cartao::dados();
        const bool voltar = acao == Acao::Voltar;
        const bool enter = acao == Acao::Confirmar;
        using A = Cartao::Acoes;
        if (voltar || (enter && acoes.atual() == A::Voltar)) tela = Tela::Lista;
        else if (acao == Acao::Cima || acao == Acao::Baixo) {
            const auto antes = acoes.linha;
            acoes.mover(acao == Acao::Baixo);
            return vista().atualizarSelecao(antes);
        } else if (!enter || !A::disponivel(acoes.atual(), sd.atual().diretorio, transferencia.pendente()))
            return false;
        else if (acoes.atual() == A::Copiar || acoes.atual() == A::Mover) {
            if (!transferencia.selecionar(sd.pasta.caminho, sd.atual().nome, acoes.atual() == A::Mover))
                return false;
            tela = Tela::Lista;
        } else if (acoes.atual() == A::Colar) {
            avisoNome = Cartao::erroNome(transferencia.nome, sd.pasta, false);
            if (!avisoNome) return iniciarColagem();
            editarNome(transferencia.nome, true);
            avisoNome = "Escolha outro nome";
        } else if (acoes.atual() == A::Excluir) {
            confirmacao = {};
            inicioDica = millis();
            tela = Tela::ConfirmarExclusao;
        } else {
            const bool renomear = acoes.atual() == A::Renomear;
            editarNome(renomear ? sd.atual().nome : "", renomear && !sd.atual().diretorio);
        }
        return true;
    }

    static bool tratarConfirmacao(Acao acao) {
        const bool exclusao = tela == Tela::ConfirmarExclusao;
        using Resultado = Cartao::Confirmacao::Resultado;
        const bool antes = confirmacao.selecionado;
        const auto resultado = confirmacao.aplicar(acao);
        if (resultado == Resultado::Aguardar) {
            if (antes != confirmacao.selecionado) vista().atualizarConfirmacao();
            return false;
        }
        if (resultado == Resultado::Confirmar) {
            if (exclusao) return iniciarLeitura(excluir, Tela::Lista, Operacao::Excluir);
            transferencia.limpar();
            return iniciarLeitura(Cartao::formatar, Tela::Formatado, Operacao::Formatar);
        }
        if (resultado == Resultado::Cancelar) {
            if (exclusao) tela = Tela::Acoes;
            else {
                Cartao::fechar();
                tela = Tela::Fechada;
            }
        }
        return true;
    }

    bool tratar(Acao acao) {
        if (tela == Tela::Lendo) {
            if (acao == Acao::Voltar) {
                if (tarefa.estado().operacao() == Operacao::Transferir) transferencia.cancelar();
                else tarefa.cancelarLeitura();
            }
            return false;
        }
        if (tela == Tela::Lista) return tratarLista(acao);
        if (tela == Tela::Previa) return tratarPrevia(acao);
        if (tela == Tela::Acoes) return tratarAcoes(acao);
        if (tela == Tela::ConfirmarExclusao || tela == Tela::ConfirmarFormato)
            return tratarConfirmacao(acao);

        const bool previa = tela == Tela::Arquivo && acao == Acao::Confirmar && Visualizador::suportado();
        switch (navegarTela(tela, acao, previa)) {
            case Destino::Ignorar: return false;
            case Destino::ConsultarInterno: abrirInterno(); break;
            case Destino::FecharInterno: tela = Tela::Fechada; break;
            case Destino::FecharCartao:
                Cartao::fechar();
                tela = Tela::Fechada;
                break;
            case Destino::Reabrir:
                switch (modo) {
                    case Modo::Formatacao: abrirFormatacao(); break;
                    case Modo::Audio: abrirAudio(); break;
                    case Modo::Scripts: abrirScripts(mostrarLeiturasScripts); break;
                    case Modo::Arquivos: abrir(); break;
                }
                break;
            case Destino::Listar:
                return iniciarLeitura([] { return Cartao::presente() && Cartao::listar(); }, Tela::Lista);
            case Destino::Lista: tela = Tela::Lista; break;
            case Destino::PararAudio:
                Reprodutor::parar();
                tela = Tela::Lista;
                break;
            case Destino::AlternarAudio: Reprodutor::alternar(); break;
            case Destino::AbrirPrevia:
                Visualizador::iniciar(arquivo.bytes);
                return iniciarLeitura(Visualizador::carregar, Tela::Previa);
            case Destino::TrechoSeguinte:
                if (!*vista().trechoNome(paginaNome + 1)) return false;
                ++paginaNome;
                break;
            case Destino::TrechoAnterior:
                if (!paginaNome) return false;
                --paginaNome;
                break;
        }
        return true;
    }
}
