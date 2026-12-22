#pragma once

#include <core/Ajuste.h>

namespace Ajustes {
    extern Ajuste brilho;
    extern Ajuste volume;
    void iniciar();
    bool restaurarPadroes();
    bool ajustar(Ajuste& ajuste, bool aumentar);
    bool salvar(Ajuste& ajuste);
    void cancelar(Ajuste& ajuste);
}
