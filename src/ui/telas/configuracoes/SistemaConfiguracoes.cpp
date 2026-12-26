#include "SistemaConfiguracoes.h"
#include "config/Preferencias.h"
#include "services/armazenamento/PerfilSD.h"
#include "services/sistema/Relogio.h"
#include "ui/telas/explorador/Explorador.h"
#include "ui/telas/menu/Submenus.h"
#include <Arduino.h>

namespace Menu {
namespace Configuracoes {
namespace SistemaConfiguracoes {
    static Sistema sistema;
    static Relogio::Edicao relogio(tm{});
    static bool erroAoSalvar = false;

    const Sistema& estado() { return sistema; }
    void abrirEnergia() { sistema.abrirEnergia(); }
    void abrirArmazenamento() { sistema.abrirArmazenamento(); }
    void abrirDataHora() {
        sistema.abrirDataHora();
        relogio = Relogio::abrir();
        erroAoSalvar = false;
    }

    void desenharDataHora() { desenharRelogio(relogio, erroAoSalvar); }

    bool ocupada() { return sistema.fase() == Sistema::Fase::Ocupado; }

    bool concluirTransferencia() {
        const auto fim = PerfilSD::resultado();
        if (fim == PerfilSD::Resultado::Pendente) return false;
        if (fim == PerfilSD::Resultado::Importado) ESP.restart();
        sistema.concluir(fim == PerfilSD::Resultado::Salvo, PerfilSD::mensagem(fim));
        return true;
    }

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

    bool tratar(Acao acao) {
        if (sistema.fase() == Sistema::Fase::DataHora) return editarDataHora(acao);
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

}
}
}
