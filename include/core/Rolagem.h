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
}
