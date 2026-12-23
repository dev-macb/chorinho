#pragma once

#include <stdint.h>

namespace Cachorro {
    bool iniciar(bool limparTela = true);
    void atualizar(uint32_t tempoCorrida, int centroY = -1, float escala = 2);
    void finalizar();
}
