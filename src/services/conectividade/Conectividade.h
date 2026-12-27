#pragma once
#include <core/conectividade/Radio.h>

namespace Conectividade {
    void iniciar();
    bool configurarWifi(bool ligar);
    bool configurarBle(bool ligar);
    bool ativo(Radio radio);
    void alternar(Radio radio);
    const char* aviso(Radio radio);
}
