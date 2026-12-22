#pragma once
#include <stdint.h>

namespace Bloqueio {
    void iniciar(uint32_t tempo = 0);
    void atualizar(uint32_t tempo);
}
