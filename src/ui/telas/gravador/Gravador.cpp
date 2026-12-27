#include "ui/Desempenho.h"
#include "Gravador.h"
#include "services/audio/Microfone.h"
#include "ui/componentes/Texto.h"
#include <core/audio/Captura.h>
#include <core/interface/Desenho.h>

namespace Gravador {
    using Captura::bandas;
    using Microfone::Estado;
    using namespace Menu;

    bool aberto() { return Microfone::estado() != Estado::Fechado; }
    bool monitorando() { return Microfone::monitorando(); }
    void abrir() { Microfone::abrir(); }
    void interromper() { Microfone::encerrar(); }

    bool tratar(Acao acao) {
        if (acao == Acao::Voltar) {
            Microfone::fechar();
            return true;
        }
        if (acao != Acao::Confirmar) return false;
        if (!monitorando()) abrir();
        else if (Microfone::estado() == Estado::Monitor) Microfone::gravar();
        else Microfone::alternarPausa();
        return true;
    }

    static void painel(bool telaLimpa = false) {
        static uint8_t alturas[bandas];
        static unsigned ultimoSegundo;
        const auto seg = Microfone::segundos();
        const auto* barras = Microfone::espectro();
#ifdef CHORINHO_MEDIR_UI
        if (!telaLimpa && seg == ultimoSegundo &&
            !memcmp(alturas, barras, sizeof alturas)) return;
#endif
        UI_PARCIAL();
        auto& lcd = M5Cardputer.Display;
        lcd.startWrite();
        for (unsigned i = 0; i < bandas; ++i) {
            const int h = barras[i];
            if (telaLimpa) {
                // O fundo ja foi limpo pelo menu. Falta a marca mesmo em silencio.
                if (h) lcd.fillRect(9 + 8 * i, 105 - h, 6, h, Tema::destaque);
                lcd.fillRect(9 + 8 * i, 103 - h, 6, 2, Tema::titulo);
            } else {
                Desenho::atualizarBarra(alturas[i], h, [i](int base, int altura, Desenho::Faixa faixa) {
                    const auto cor = faixa == Desenho::Faixa::Marca ? Tema::titulo :
                                     faixa == Desenho::Faixa::Corpo ? Tema::destaque : Tema::fundo;
                    M5Cardputer.Display.fillRect(9 + 8 * i, 105 - base - altura, 6, altura, cor);
                });
            }
            alturas[i] = h;
        }
        if (telaLimpa || seg != ultimoSegundo) {
            char tempo[24];
            snprintf(tempo, sizeof tempo, "%02u:%02u", seg / 60, seg % 60);
            if (!telaLimpa) lcd.fillRect(136, 26, 100, 25, Tema::fundo);
            escrever(tempo, 186, 28, 96, Tema::texto, Layout::Fonte::destaque);
            ultimoSegundo = seg;
        }
        lcd.endWrite();
    }

    bool atualizar(bool visivel) {
        const auto mudanca = Microfone::atualizar(visivel);
        if (mudanca == Microfone::Atualizacao::Espectro) painel();
        return mudanca == Microfone::Atualizacao::Encerrada;
    }

    void desenhar() {
        const auto estado = Microfone::estado();
        UI_TELA(estado == Estado::Gravando ? "gravando" : estado == Estado::Pausado ? "gravador_pausa" :
                estado == Estado::Monitor ? "microfone" : "gravador_resultado");
        Menu::cabecalho("Gravador");
        if (!monitorando()) {
            const bool salvo = estado == Estado::Salvo;
            Menu::centralizar(salvo ? "Gravação salva" : Microfone::aviso(), 43, salvo ? Tema::ativo : Tema::perigo, 1.35f);
            if (salvo) Menu::centralizar(Microfone::caminhoSalvo(), 76, Tema::texto);
            dica(salvo ? "Enter: nova   Esc: voltar" : "Enter: tentar de novo   Esc: voltar");
            return;
        }
        const bool gravando = estado == Estado::Gravando;
        const bool pausa = estado == Estado::Pausado;
        escrever(gravando ? "Gravando" : pausa ? "Pausado" : "Microfone", 68, 30, 120,
                 gravando ? Tema::perigo : Tema::texto, Layout::Fonte::titulo);
        painel(true);
        dica(gravando ? "Enter: pausar   Esc: salvar" : pausa ? "Enter: retomar   Esc: salvar" :
             "Enter: gravar   Esc: voltar");
    }
}
