#include "ui/Desempenho.h"
#include "Configuracoes.h"
#include "AjustesTela.h"
#include "SistemaConfiguracoes.h"
#include "ui/telas/menu/Submenus.h"
#include "ui/componentes/Lista.h"

namespace Menu {
namespace Configuracoes {
    static bool emConectividade = false;
    static size_t linhaRadio = 0;

    bool ocupada() { return SistemaConfiguracoes::ocupada(); }
    bool concluirTransferencia() { return SistemaConfiguracoes::concluirTransferencia(); }
    bool exibindoBateria() { return SistemaConfiguracoes::estado().fase() == Sistema::Fase::Bateria; }
    void atualizarBateria() { desenharBateria(false); }

    static bool tratarRadio(Acao acao) {
        if (acao == Acao::Voltar || (acao == Acao::Confirmar && !linhaRadio))
            emConectividade = false;
        else if (acao == Acao::Cima) linhaRadio = (linhaRadio + 2) % 3;
        else if (acao == Acao::Baixo) linhaRadio = (linhaRadio + 1) % 3;
        else if (acao == Acao::Confirmar) Conectividade::alternar(radios[linhaRadio - 1]);
        else return false;
        return true;
    }

    bool aberta() {
        return AjustesTela::aberta() || emConectividade || SistemaConfiguracoes::estado().fase() != Sistema::Fase::Fechado;
    }

    bool abrir(const Estado& estado) {
        switch (estado.destino()) {
            case Destino::Tela: AjustesTela::abrir(); break;
            case Destino::Energia: SistemaConfiguracoes::abrirEnergia(); break;
            case Destino::Armazenamento: SistemaConfiguracoes::abrirArmazenamento(); break;
            case Destino::DataHora: SistemaConfiguracoes::abrirDataHora(); break;
            case Destino::Conectividade:
                emConectividade = true;
                linhaRadio = primeiraOpcao;
                break;
            default: return false;
        }
        return true;
    }

    static bool aplicar(Acao acao) {
        if (emConectividade) return tratarRadio(acao);
        if (SistemaConfiguracoes::estado().fase() != Sistema::Fase::Fechado) return SistemaConfiguracoes::tratar(acao);
        return AjustesTela::tratar(acao);
    }

    static unsigned selecao(const Estado& estado) {
        if (AjustesTela::aberta()) return AjustesTela::selecao();
        if (emConectividade) return linhaRadio;
        if (SistemaConfiguracoes::estado().fase() == Sistema::Fase::Lista) return SistemaConfiguracoes::estado().linha();
        return estado.linha();
    }

    bool tratar(const Estado& estado, Acao acao) {
        const bool lista = AjustesTela::aberta() || emConectividade || SistemaConfiguracoes::estado().fase() == Sistema::Fase::Lista;
        const bool mover = acao == Acao::Cima || acao == Acao::Baixo;
        const bool ajustar = AjustesTela::aberta() && (acao == Acao::Esquerda || acao == Acao::Direita);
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
            if (AjustesTela::aberta()) AjustesTela::desenhar(linhas);
            else desenharSubmenu(estado, SistemaConfiguracoes::estado(), emConectividade, linhaRadio, linhas);
        });
        return false;
    }

#ifdef CHORINHO_MEDIR_UI
    static const char* nomeTela(const Estado& estado) {
        switch (SistemaConfiguracoes::estado().fase()) {
            case Sistema::Fase::DataHora: return "data_hora";
            case Sistema::Fase::Bateria: return "bateria";
            case Sistema::Fase::Lista: return SistemaConfiguracoes::estado().emArmazenamento() ? "armazenamento" : "energia";
            case Sistema::Fase::Confirmacao: return "confirmar_sistema";
            case Sistema::Fase::Ocupado: return "perfil_sd";
            case Sistema::Fase::Sucesso:
            case Sistema::Fase::Erro: return "resultado_sistema";
            case Sistema::Fase::Fechado: break;
        }
        if (AjustesTela::aberta()) return "tela_notificacao";
        if (emConectividade) return "conectividade";
        if (estado.emSobre()) return "sobre";
        if (estado.emUsb()) return "usb";
        if (estado.emBluetooth()) return "bluetooth";
        return nomes[estado.categoria()];
    }
#endif

    void desenhar(const Estado& estado) {
        UI_TELA(nomeTela(estado));
        if (SistemaConfiguracoes::estado().fase() == Sistema::Fase::DataHora) SistemaConfiguracoes::desenharDataHora();
        else if (exibindoBateria()) desenharBateria();
        else if (AjustesTela::aberta()) AjustesTela::desenhar();
        else if (estado.emSobre()) desenharSobre();
        else desenharSubmenu(estado, SistemaConfiguracoes::estado(), emConectividade, linhaRadio);
    }
}
}
