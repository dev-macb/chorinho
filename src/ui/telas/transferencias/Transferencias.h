#pragma once
#include <core/interface/MenuPrincipal.h>

namespace Transferencias {
    bool aberta();
    void abrir();
    bool tratar(Menu::Acao acao);
    bool atualizar();
    void desenhar();
}
