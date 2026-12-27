#include "ui/Desempenho.h"
#include "Explorador.h"
#include "SessaoExplorador.h"
#include "Visualizador.h"
#include "services/audio/Reprodutor.h"

namespace Explorador {
    using namespace Menu;

    SessaoExplorador SessaoExplorador::instancia;

    static bool montarVolume() { return Cartao::montar(Cartao::Uso::Explorador); }

    Vista SessaoExplorador::vista() const {
        return {tela, modo, Cartao::dados(), acoes, transferencia, interno, arquivo, campo,
                avisoNome, avisoExclusao, paginaNome, confirmacao.selecionado, inicioDica,
                modo == Modo::Scripts && !mostrarLeiturasScripts};
    }

    bool SessaoExplorador::aberto() const { return tela != Tela::Fechada; }

    void SessaoExplorador::falha() {
        Reprodutor::parar();
        transferencia.limpar();
        Visualizador::liberar();
        Cartao::desmontar(Cartao::Uso::Explorador);
        tela = Tela::Erro;
    }

    void SessaoExplorador::desenhar() const {
#ifdef CHORINHO_MEDIR_UI
        static const char* const telas[] = {
            "fechada", "leitura_sd", "erro_sd", "confirmar_formato", "formatado", "erro_formato",
            "resumo_sd", "arquivos", "acoes_sd", "editar_nome", "aviso_copia", "confirmar_exclusao",
            "erro_exclusao", "detalhes", "previa", "reprodutor", "interno", "editor_texto"
        };
        static_assert(sizeof telas / sizeof *telas == unsigned(Tela::EditarTexto) + 1, "Telas do explorador");
        if (tela == Tela::Lista && modo != Modo::Arquivos)
            UI_TELA(modo == Modo::Audio ? "lista_audio" : "lista_scripts");
        else if (tela == Tela::Lendo && tarefa.estado().operacao() == Operacao::Transferir)
            UI_TELA("transferencia_sd");
        else UI_TELA(telas[unsigned(tela)]);
#endif
        if (tela == Tela::EditarTexto) return desenharEditor();
        if (tela != Tela::Lendo) return vista().desenhar();
        const auto& ciclo = tarefa.estado();
        IndicadorSD::desenhar(modo, ciclo.operacao(), transferencia.mover,
                              transferencia.progresso.load(), ciclo.decorrido(millis()));
    }

    void SessaoExplorador::abrirAudio() {
        modo = Modo::Audio;
        transferencia.limpar();
        iniciarLeitura(Cartao::montarAudio, Tela::Lista, Operacao::Montar);
    }

    void SessaoExplorador::abrirScripts(bool mostrarLeituras) {
        modo = Modo::Scripts;
        mostrarLeiturasScripts = mostrarLeituras;
        transferencia.limpar();
        iniciarLeitura(Cartao::montarScripts, Tela::Lista, Operacao::Montar);
    }

    void SessaoExplorador::abrirFormatacao() {
        modo = Modo::Formatacao;
        confirmacao = {};
        transferencia.limpar();
        iniciarLeitura(montarVolume, Tela::ConfirmarFormato, Operacao::Montar);
    }

    void SessaoExplorador::abrir() {
        modo = Modo::Arquivos;
        transferencia.limpar();
        iniciarLeitura(montarVolume, Tela::Resumo, Operacao::Montar);
    }

    void SessaoExplorador::abrirInterno() {
        modo = Modo::Arquivos;
        interno = Interno::consultar();
        tela = Tela::Interno;
    }

    bool SessaoExplorador::verificar(bool visivel) {
        if (tela == Tela::Lendo) return atualizarLeitura(visivel);
        if (tela == Tela::Audio && Reprodutor::atualizar()) {
            if (!Reprodutor::tocando() || Reprodutor::erro()) return true;
            if (visivel) vista().atualizarAudio();
        }
        if (tela == Tela::Previa && Visualizador::atualizarSimulacao(visivel)) return true;
        if (tela == Tela::Interno || tela == Tela::ErroFormato || tela == Tela::EditarTexto) return false;
        if (visivel && (tela == Tela::Acoes || tela == Tela::ConfirmarExclusao)) vista().atualizarDica();
        if (!aberto() || tela == Tela::Erro || millis() - consulta < 2000) return false;
        consulta = millis();
        if (Cartao::presente()) return false;
        falha();
        return true;
    }

    bool SessaoExplorador::tratarLista(Acao acao) {
        const auto& sd = Cartao::dados();
        const auto comando = navegarLista(modo, acao, sd.pasta, sd.mais,
                                          sd.atual().diretorio, transferencia.pendente());
        switch (comando) {
            case Comando::Ignorar: return false;
            case Comando::Fechar:
                Cartao::desmontar(Cartao::Uso::Explorador);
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
                return iniciarLeitura([] { return Cartao::presente() && Cartao::metadados(instancia.arquivo); }, Tela::Arquivo);
            case Comando::Reproduzir:
                tela = Tela::Audio;
                Reprodutor::iniciar();
                break;
            case Comando::VerScript:
                return iniciarLeitura([] {
                    if (!Cartao::metadados(instancia.arquivo)) return false;
                    Visualizador::iniciar(instancia.arquivo.bytes, true);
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

    bool SessaoExplorador::tratarPrevia(Acao acao) {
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
                return iniciarLeitura(Visualizador::carregar, tela);
        }
        return true;
    }

    bool SessaoExplorador::tratar(Acao acao) {
        if (tela == Tela::Lendo) {
            if (acao == Acao::Voltar) cancelarLeitura();
            return false;
        }
        if (tela == Tela::Lista) return tratarLista(acao);
        if (tela == Tela::Previa) return tratarPrevia(acao);
        if (tela == Tela::Acoes) return tratarAcoes(acao);
        if (tela == Tela::ConfirmarExclusao || tela == Tela::ConfirmarFormato)
            return tratarConfirmacao(acao);

        const bool previa = tela == Tela::Arquivo && acao == Acao::Confirmar && Visualizador::suportado();
        const bool editavel = tela == Tela::Arquivo && acao == Acao::Editar &&
                              Cartao::textoEditavel(Cartao::dados().atual().nome);
        switch (navegarTela(tela, acao, previa, editavel)) {
            case Destino::Ignorar: return false;
            case Destino::ConsultarInterno: abrirInterno(); break;
            case Destino::FecharInterno: tela = Tela::Fechada; break;
            case Destino::FecharCartao:
                Cartao::desmontar(Cartao::Uso::Explorador);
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
            case Destino::AbrirEditor:
                confirmarSaidaEditor = false;
                avisoSalvarTexto = nullptr;
                limiteEditor = false;
                return iniciarLeitura(carregarTexto, Tela::EditarTexto);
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

    bool aberto() { return SessaoExplorador::atual().aberto(); }
    void abrir() { SessaoExplorador::atual().abrir(); }
    void abrirAudio() { SessaoExplorador::atual().abrirAudio(); }
    void abrirScripts(bool mostrarLeituras) { SessaoExplorador::atual().abrirScripts(mostrarLeituras); }
    void abrirFormatacao() { SessaoExplorador::atual().abrirFormatacao(); }
    void abrirInterno() { SessaoExplorador::atual().abrirInterno(); }
    bool simulando() { return Visualizador::simulando(); }
    void pararSimulacao() { Visualizador::pararSimulacao(); }
    bool editando() { return SessaoExplorador::atual().editando(); }
    bool editar() { return SessaoExplorador::atual().editar(); }
    bool verificar(bool visivel) { return SessaoExplorador::atual().verificar(visivel); }
    bool tratar(Acao acao) { return SessaoExplorador::atual().tratar(acao); }
    void desenhar() { SessaoExplorador::atual().desenhar(); }
}
