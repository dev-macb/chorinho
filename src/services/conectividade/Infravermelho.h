#pragma once
#include <core/conectividade/OndaIR.h>

namespace Infravermelho {
    void iniciar();
    const Emissor& emissor();
    bool transmitir(Codigo codigo);
    bool transmitir(const Onda& onda);
    void atualizar();
    void cancelar();
}
