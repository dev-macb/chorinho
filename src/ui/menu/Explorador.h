#pragma once
#include <core/MenuPrincipal.h>

namespace Explorador {
    bool aberto();
    void abrir();
    void abrirInterno();
    bool verificar();
    bool tratar(Menu::Acao acao);
    void desenhar();
}
