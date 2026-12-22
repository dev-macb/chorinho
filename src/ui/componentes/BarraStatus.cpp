#include "ui/Desempenho.h"
#include "BarraStatus.h"
#include "DesenhoIcone.h"
#include "Texto.h"

namespace Menu {
    static int larguraCarga(int nivel) {
        return nivel < 0 ? -1 : (16 * nivel + 50) / 100;
    }

    static void desenharCarga(int largura, bool verde) {
        auto& tela = M5Cardputer.Display;
        const auto contorno = largura < 0 ? Tema::secundario : verde ? Tema::ativo : Tema::texto;
        tela.drawRect(210, 5, 20, 10, contorno);
        tela.fillRect(230, 8, 2, 4, contorno);
        tela.fillRect(212, 7, 16, 6, Tema::fundo);
        if (largura > 0) tela.fillRect(212, 7, largura, 6, verde ? Tema::ativo : Tema::destaque);
    }

    void desenharStatus(Status atual, bool forcar) {
        static Status anterior = {-1, -1, false, false};
        const int carga = larguraCarga(atual.nivel);
        const bool bateria = forcar || carga != larguraCarga(anterior.nivel) ||
                             atual.carregando != anterior.carregando;
        const bool hora = forcar || atual.minutoDoDia != anterior.minutoDoDia;
        const bool icone = forcar || atual.relogioAtivo != anterior.relogioAtivo;
        if (!bateria && !hora && !icone) return;
        UI_PARCIAL();

        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        if (icone) {
            tela.fillRect(8, 2, 16, 16, Tema::fundo);
            if (atual.relogioAtivo) desenharIcone(Icones::Relogio, 8, 2, Tema::destaque);
        }
        if (hora) {
            char texto[6] = "--:--";
            const int m = atual.minutoDoDia;
            if (m >= 0) snprintf(texto, sizeof texto, "%02d:%02d", m / 60, m % 60);
            const int centro = tela.width() / 2;
            tela.fillRect(centro - 24, 0, 48, 20, Tema::fundo);
            escrever(texto, centro, 3, 48, Tema::texto);
        }
        if (bateria) desenharCarga(carga, atual.carregando);
        tela.endWrite();
        anterior = atual;
    }
}
