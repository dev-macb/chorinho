#pragma once

#include "MenuPrincipal.h"
#include <stdint.h>

namespace Menu {
    // Posição do carrossel e tempo de cada ícone. A posição cresce para a direita e, durante
    // a transição, pode passar dos limites para que a volta circular siga o mesmo sentido.
    class Carrossel {
        float posicao = 0, origem = 0;
        int destino = 0;
        bool movendo = false;
        uint32_t inicio = 0, ultimo = 0;
        uint32_t tempos[quantidade] = {};

    public:
        enum class Quadro { Nenhum, Centro, Faixa };
        static constexpr uint32_t duracao = 240;
        static constexpr uint32_t intervaloTransicao = 33, intervaloParado = 66;

        static size_t indice(int casa) {
            const int n = int(quantidade);
            return size_t((casa % n + n) % n);
        }

        float atual() const { return posicao; }
        bool emTransicao() const { return movendo; }
        uint32_t tempo(size_t categoria) const { return tempos[categoria]; }

        // Mostra a categoria sem transição e recomeça a animação do ícone.
        void fixar(size_t categoria, uint32_t agora) {
            destino = int(categoria);
            posicao = origem = float(destino);
            movendo = false;
            tempos[categoria] = 0;
            ultimo = agora;
        }

        // Parte de onde o carrossel está, mesmo no meio de outra transição.
        void navegar(size_t categoria, uint32_t agora) {
            const size_t antes = indice(destino);
            if (categoria == antes) return;
            destino += categoria == indice(destino + 1) ? 1 : -1;
            origem = posicao;
            movendo = true;
            tempos[categoria] = 0;
            inicio = ultimo = agora;
        }

        // Os ícones só avançam com o carrossel parado.
        Quadro atualizar(uint32_t agora) {
            const uint32_t passou = agora - ultimo;
            if (passou < (movendo ? intervaloTransicao : intervaloParado)) return Quadro::Nenhum;
            ultimo = agora;
            if (!movendo) {
                tempos[indice(destino)] += passou;
                return Quadro::Centro;
            }
            if (agora - inicio >= duracao) {
                movendo = false;
                destino = int(indice(destino));
                posicao = origem = float(destino);
            } else {
                const float falta = 1 - float(agora - inicio) / duracao;
                posicao = origem + (destino - origem) * (1 - falta * falta * falta);
            }
            return Quadro::Faixa;
        }
    };
}
