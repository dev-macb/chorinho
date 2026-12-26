#pragma once

#include <stddef.h>
#include <stdint.h>

namespace Desenho {
    // Cada trecho horizontal contiguo vira uma unica escrita no display.
    template<class Linha, size_t N, class Emitir>
    void trechos(const Linha (&mapa)[N], Emitir emitir) {
        static_assert(sizeof(Linha) * 8 == N, "Mapa quadrado esperado");
        for (unsigned y = 0; y < N; ++y) {
            unsigned x = 0;
            const auto aceso = [&](unsigned coluna) {
                return mapa[y] & (1u << (N - 1 - coluna));
            };
            while (x < N) {
                if (!aceso(x)) { ++x; continue; }
                const unsigned inicio = x++;
                while (x < N && aceso(x)) ++x;
                emitir(inicio, y, x - inicio);
            }
        }
    }

    // A barra termina em uma marca de dois pixels acima do corpo.
    enum class Faixa { Fundo, Corpo, Marca };
    template<class Pintar>
    void atualizarBarra(int anterior, int altura, Pintar pintar) {
        if (anterior == altura) return;
        if (altura < anterior) pintar(altura + 2, anterior - altura, Faixa::Fundo);
        if (altura > anterior) pintar(anterior, altura - anterior, Faixa::Corpo);
        pintar(altura, 2, Faixa::Marca);
    }
}
