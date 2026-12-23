#pragma once
#include <core/armazenamento/Espaco.h>

namespace Interno {
    struct Consulta {
        Espaco arquivos;
        uint32_t particao;
    };
    Consulta consultar();
}
