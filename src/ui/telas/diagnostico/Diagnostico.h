#pragma once
#include <core/sistema/Diagnostico.h>

namespace Diagnostico {
    void abrir();
    bool aberto();
    bool tratar(Menu::Acao acao);
    bool verificar(bool visivel = true);
    void desenhar();
}
