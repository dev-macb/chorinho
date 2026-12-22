#pragma once
#include <core/Tempo.h>

namespace Tempo {
    extern Motor motor;
    uint64_t agora();
    void iniciar();
    void atualizar();
    bool salvar(const Preferencias& config);
    void dispensar(bool adiar);
}
