#include "ui/Desempenho.h"
#include "BarraStatus.h"
#include "DesenhoIcone.h"
#include "Texto.h"

namespace Menu {
    static int larguraCarga(int nivel) {
        return nivel < 0 ? -1 : (16 * nivel + 50) / 100;
    }

    // Os ícones ativos encostam à esquerda. Com os quatro, terminam em 84 e a hora começa em 96.
    static void desenharIcones(uint8_t mapa, int emCena) {
        static const Icones::Simbolo simbolos[] = {Icones::Cartao, Icones::Relogio, Icones::Bluetooth, Icones::Wifi};
        M5Cardputer.Display.fillRect(8, 2, 76, 16, Tema::fundo);
        int x = 8;
        for (int i = 0; i < 4; ++i) {
            if (!(mapa & (1u << i))) continue;
            desenharIcone(simbolos[i], x, 2, i == emCena ? Tema::titulo : Tema::destaque);
            x += 20;
        }
    }

    static void desenharCarga(int largura, bool verde, bool baixa) {
        auto& tela = M5Cardputer.Display;
        const auto contorno = largura < 0 ? Tema::secundario : verde ? Tema::ativo :
                              baixa ? Tema::perigo : Tema::texto;
        tela.drawRect(210, 5, 20, 10, contorno);
        tela.fillRect(230, 8, 2, 4, contorno);
        tela.fillRect(212, 7, 16, 6, Tema::fundo);
        if (largura > 0) tela.fillRect(212, 7, largura, 6, verde ? Tema::ativo : baixa ? Tema::perigo : Tema::destaque);
    }

    void desenharStatus(Status atual, bool forcar) {
        static Status anterior = {-1, -1, false, false, 0, -1};
        const int carga = larguraCarga(atual.nivel);
        const bool bateria = forcar || carga != larguraCarga(anterior.nivel) ||
                             atual.carregando != anterior.carregando ||
                             atual.bateriaBaixa != anterior.bateriaBaixa;
        const bool hora = forcar || atual.minutoDoDia != anterior.minutoDoDia;
        const bool icone = forcar || atual.icones != anterior.icones || atual.emCena != anterior.emCena;
        if (!bateria && !hora && !icone) return;
        UI_PARCIAL();

        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        if (icone) desenharIcones(atual.icones, atual.emCena);
        if (hora) {
            char texto[6] = "--:--";
            const int m = atual.minutoDoDia;
            if (m >= 0) snprintf(texto, sizeof texto, "%02d:%02d", m / 60, m % 60);
            const int centro = tela.width() / 2;
            tela.fillRect(centro - 24, 0, 48, 20, Tema::fundo);
            escrever(texto, centro, 3, 48, Tema::texto);
        }
        if (bateria) desenharCarga(carga, atual.carregando, atual.bateriaBaixa);
        tela.endWrite();
        anterior = atual;
    }
}
