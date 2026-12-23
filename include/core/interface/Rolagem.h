#pragma once
#include <stdint.h>

namespace Rolagem {
    inline int deslocamento(uint32_t tempo, int excesso, uint32_t passo = 35) {
        if (excesso <= 0) return 0;
        constexpr uint32_t pausa = 1200;
        const uint32_t fase = tempo % (2 * pausa + excesso * passo);
        if (fase <= pausa) return 0;
        const int x = (fase - pausa) / passo;
        return x > excesso ? excesso : x;
    }

    class Rotulo {
        uint32_t inicio = 0;
        int excesso = 0;
        int anterior = 0;

    public:
        void preparar(uint32_t instante, int excedente) {
            inicio = instante;
            excesso = excedente;
            anterior = -1;
        }

        void parar() { excesso = anterior = 0; }
        bool parado() const { return excesso <= 0 && anterior == 0; }

        // O primeiro quadro sempre aparece, inclusive para texto centralizado.
        bool mudou(uint32_t agora, uint32_t passo) {
            const int x = deslocamento(agora - inicio, excesso, passo);
            if (x == anterior) return false;
            anterior = x;
            return true;
        }

        int deslocamentoX() const { return excesso < 0 ? excesso / 2 : anterior; }
    };
}
