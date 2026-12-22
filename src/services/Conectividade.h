#pragma once
#include <core/Radio.h>

namespace Conectividade {
    void iniciar();
    bool configurarBle(bool ligar);
    bool ativo(Radio radio);
    void alternar(Radio radio);
    const char* aviso(Radio radio);
}
