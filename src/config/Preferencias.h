#pragma once
#include <config/Perfil.h>

namespace Config {
    const Perfil& atual();
    void iniciar();
    bool salvar(const Perfil& perfil);
    bool restaurar();
}
