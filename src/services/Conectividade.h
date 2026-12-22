#pragma once
#include <core/Radio.h>

namespace Conectividade {
    void iniciar();
    bool ativo(Radio radio);
    void alternar(Radio radio);
    const char* aviso(Radio radio);
}
