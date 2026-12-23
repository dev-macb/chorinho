#pragma once

#include "Icones.h"
#include <core/interface/Desenho.h>
#include <M5Cardputer.h>

namespace Menu {
    template<class Linha, size_t N>
    void desenharMapa(const Linha (&mapa)[N], int x, int y, int escala, uint16_t cor) {
        Desenho::trechos(mapa, [&](int coluna, int linha, int largura) {
            M5Cardputer.Display.fillRect(x + coluna * escala, y + linha * escala,
                                        largura * escala, escala, cor);
        });
    }

    inline void desenharIcone(Icones::Simbolo simbolo, int esquerda, int topo, uint16_t cor) {
        desenharMapa(Icones::simbolos[simbolo], esquerda, topo, 2, cor);
    }
}
