#pragma once
#include <core/Espaco.h>

namespace Interno {
    struct Consulta {
        Espaco arquivos;
        uint32_t particao;
    };
    Consulta consultar();
}
