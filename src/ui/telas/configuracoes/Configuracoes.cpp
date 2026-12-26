#include "ui/Desempenho.h"
#include "Configuracoes.h"
#include "ui/telas/menu/Submenus.h"
#include "ui/componentes/Lista.h"
#include "ui/telas/explorador/Explorador.h"
#include "config/Preferencias.h"
#include "services/armazenamento/PerfilSD.h"
#include "services/sistema/Ajustes.h"
#include "services/sistema/Energia.h"
#include "services/sistema/Relogio.h"
#include <Arduino.h>

namespace Menu {
namespace Configuracoes {
    static Sistema sistema;
    static bool emConectividade = false;
    static size_t linhaRadio = 0;
    static bool emTela = false;
    static PainelTela::Item linhaTela = PainelTela::Brilho;
    static bool iniciarBloqueado = false;
    static Relogio::Edicao relogio(tm{});
    static bool erroPrevia = false;
    static bool erroAoSalvar = false;

    bool ocupada() { return sistema.fase() == Sistema::Fase::Ocupado; }

    bool concluirTransferencia() {
        const auto fim = PerfilSD::resultado();
        if (fim == PerfilSD::Resultado::Pendente) return false;
        if (fim == PerfilSD::Resultado::Importado) ESP.restart();
        sistema.concluir(fim == PerfilSD::Resultado::Salvo, PerfilSD::mensagem(fim));
        return true;
    }

    bool exibindoBateria() { return sistema.fase() == Sistema::Fase::Bateria; }
    void atualizarBateria() { desenharBateria(false); }

    static bool editarDataHora(Acao acao) {
        const int anterior = relogio.campo;
        const bool erroAnterior = erroAoSalvar;
        switch (acao) {
            case Acao::Voltar: sistema.aplicar(acao); break;
            case Acao::Confirmar:
                erroAoSalvar = !Relogio::salvar(relogio);
                if (!erroAoSalvar) sistema.aplicar(acao);
                break;
            case Acao::Esquerda: relogio.selecionar(-1); break;
            case Acao::Direita: relogio.selecionar(1); break;
            case Acao::Cima: relogio.ajustar(1); break;
            case Acao::Baixo: relogio.ajustar(-1); break;
            default: return false;
        }
        if (acao != Acao::Confirmar) erroAoSalvar = false;
        if (sistema.fase() != Sistema::Fase::DataHora) return true;
        desenharRelogio(relogio, erroAoSalvar, anterior, erroAnterior != erroAoSalvar);
        return false;
    }

    static bool tratarRadio(Acao acao) {
        if (acao == Acao::Voltar || (acao == Acao::Confirmar && !linhaRadio))
            emConectividade = false;
        else if (acao == Acao::Cima) linhaRadio = (linhaRadio + 2) % 3;
        else if (acao == Acao::Baixo) linhaRadio = (linhaRadio + 1) % 3;
        else if (acao == Acao::Confirmar) Conectividade::alternar(radios[linhaRadio - 1]);
        else return false;
        return true;
    }

    static bool tratarSistema(Acao acao) {
        if (ocupada()) return false;
        const bool confirmando = sistema.fase() == Sistema::Fase::Confirmacao;
        const bool sim = sistema.confirma();
        const auto pedido = sistema.aplicar(acao);
        if (confirmando && sistema.fase() == Sistema::Fase::Confirmacao) {
            if (sim != sistema.confirma()) desenharConfirmacao(sistema, true);
            return false;
        }
        if (pedido == Sistema::Pedido::PrepararFormato) {
            Explorador::abrirFormatacao();
            return true;
        }
        if (pedido == Sistema::Pedido::Exportar || pedido == Sistema::Pedido::Importar) {
            PerfilSD::transferir(pedido == Sistema::Pedido::Importar);
            return true;
        }
        if (pedido == Sistema::Pedido::Restaurar && !Config::restaurar()) {
            Serial.println("Falha ao restaurar preferencias");
            sistema.falha();
        } else if (pedido == Sistema::Pedido::Restaurar || pedido == Sistema::Pedido::Reiniciar) {
            ESP.restart();
        }
        return true;
    }

    bool aberta() {
        return emTela || emConectividade || sistema.fase() != Sistema::Fase::Fechado;
    }

    bool abrir(const Estado& estado) {
        if (estado.telaSelecionada()) {
            emTela = true;
            linhaTela = PainelTela::Brilho;
            iniciarBloqueado = Config::atual().iniciarBloqueado;
        } else if (estado.energiaSelecionada()) sistema.abrirEnergia();
        else if (estado.conectividadeSelecionada()) {
            emConectividade = true;
            linhaRadio = 0;
        } else if (estado.armazenamentoSelecionado()) sistema.abrirArmazenamento();
        else if (estado.dataHoraSelecionada()) {
            sistema.abrirDataHora();
            relogio = Relogio::abrir();
        } else return false;
        erroPrevia = erroAoSalvar = false;
        return true;
    }

    static bool aplicar(Acao acao) {
        if (sistema.fase() == Sistema::Fase::DataHora) return editarDataHora(acao);
        if (emConectividade) return tratarRadio(acao);
        if (sistema.fase() != Sistema::Fase::Fechado) return tratarSistema(acao);
        if (!emTela) return false;
        erroPrevia = false;
        if (acao == Acao::Cima || acao == Acao::Baixo) {
            linhaTela = PainelTela::mover(linhaTela, acao == Acao::Baixo);
        } else if (acao == Acao::Voltar || (linhaTela == PainelTela::Voltar && acao == Acao::Confirmar)) {
            Ajustes::cancelarTela();
            emTela = false;
        } else if (acao == Acao::Confirmar) {
            erroAoSalvar = !Ajustes::salvarTela(iniciarBloqueado);
            emTela = erroAoSalvar;
            return true;
        } else if (acao == Acao::Esquerda || acao == Acao::Direita) {
            const bool direita = acao == Acao::Direita;
            switch (linhaTela) {
                case PainelTela::Brilho: Ajustes::ajustar(Ajustes::brilho, direita); break;
                case PainelTela::Audio: erroPrevia = !Ajustes::ajustar(Ajustes::volume, direita); break;
                case PainelTela::Inatividade: Energia::tempo.ajustar(direita); break;
                case PainelTela::Bloqueio: iniciarBloqueado = !iniciarBloqueado; break;
                default: return false;
            }
        } else {
            return false;
        }
        erroAoSalvar = false;
        return true;
    }

    static unsigned selecao(const Estado& estado) {
        if (emTela) return linhaTela;
        if (emConectividade) return linhaRadio;
        if (sistema.fase() == Sistema::Fase::Lista) return sistema.linha();
        return estado.linha();
    }

    bool tratar(const Estado& estado, Acao acao) {
        const bool lista = emTela || emConectividade || sistema.fase() == Sistema::Fase::Lista;
        const bool mover = acao == Acao::Cima || acao == Acao::Baixo;
        const bool ajustar = emTela && (acao == Acao::Esquerda || acao == Acao::Direita);
        const auto antes = selecao(estado);
        if (!aplicar(acao)) return false;
        if (lista && (mover || ajustar)) return atualizarSelecao(estado, antes);
        return true;
    }

    bool atualizarSelecao(const Estado& estado, unsigned antes) {
        const auto atual = selecao(estado);
        const auto mudanca = Linhas::mudanca(antes, atual);
        if (mudanca.completa()) return true;
        atualizarLinhas(mudanca, [&](Linhas linhas) {
            if (emTela) desenharTela(linhaTela, iniciarBloqueado, erroAoSalvar, erroPrevia, linhas);
            else desenharSubmenu(estado, sistema, emConectividade, linhaRadio, linhas);
        });
        return false;
    }

#ifdef CHORINHO_MEDIR_UI
    static const char* nomeTela(const Estado& estado) {
        switch (sistema.fase()) {
            case Sistema::Fase::DataHora: return "data_hora";
            case Sistema::Fase::Bateria: return "bateria";
            case Sistema::Fase::Lista: return sistema.emArmazenamento() ? "armazenamento" : "energia";
            case Sistema::Fase::Confirmacao: return "confirmar_sistema";
            case Sistema::Fase::Ocupado: return "perfil_sd";
            case Sistema::Fase::Sucesso:
            case Sistema::Fase::Erro: return "resultado_sistema";
            case Sistema::Fase::Fechado: break;
        }
        if (emTela) return "tela_notificacao";
        if (emConectividade) return "conectividade";
        if (estado.emSobre()) return "sobre";
        if (estado.emUsb()) return "usb";
        if (estado.emBluetooth()) return "bluetooth";
        return nomes[estado.categoria()];
    }
#endif

    void desenhar(const Estado& estado) {
        UI_TELA(nomeTela(estado));
        if (sistema.fase() == Sistema::Fase::DataHora) desenharRelogio(relogio, erroAoSalvar);
        else if (exibindoBateria()) desenharBateria();
        else if (emTela) desenharTela(linhaTela, iniciarBloqueado, erroAoSalvar, erroPrevia);
        else if (estado.emSobre()) desenharSobre();
        else desenharSubmenu(estado, sistema, emConectividade, linhaRadio);
    }
}
}
