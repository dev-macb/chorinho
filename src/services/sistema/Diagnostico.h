#pragma once
#include <core/armazenamento/Espaco.h>

namespace Diagnostico {
    struct Discos {
        Espaco interno{};
        Espaco sd{};
        bool montado = false;
        bool raiz = false;
        bool falhaTarefa = false;
    };
    void consultarDiscos();
    bool consultando();
    const Discos& discos();
    bool testarSom();
    void pararSom();
}
