#pragma once
#include <core/Infravermelho.h>

namespace Infravermelho {
    void iniciar();
    const Emissor& emissor();
    bool transmitir(Codigo codigo);
    void atualizar();
    void cancelar();
}
