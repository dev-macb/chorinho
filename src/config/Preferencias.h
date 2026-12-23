#pragma once
#include <config/Perfil.h>

namespace Config {
    const Perfil& atual();
    void iniciar();
    bool salvar(const Perfil& perfil);
    bool restaurar();

    // Muda só os campos informados. Valida e grava antes de trocar o perfil em uso.
    template<class Mudanca>
    bool alterar(Mudanca mudar) {
        Perfil novo = atual();
        mudar(novo);
        return salvar(novo);
    }
}
