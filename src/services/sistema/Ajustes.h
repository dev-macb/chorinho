#pragma once

#include <core/sistema/Ajuste.h>

namespace Ajustes {
    extern Ajuste brilho;
    extern Ajuste volume;
    void iniciar();
    bool ajustar(Ajuste& ajuste, bool aumentar);
    bool salvarTela(bool iniciarBloqueado);
    void cancelarTela();
}
