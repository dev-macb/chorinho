#pragma once
#include <core/MenuPrincipal.h>

namespace Gravador {
    void abrir();
    bool aberto();
    bool monitorando();
    bool tratar(Menu::Acao acao);
    bool atualizar(bool visivel = true);
    void interromper();
    void desenhar();
}
