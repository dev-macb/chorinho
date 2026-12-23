#pragma once
#include <core/Diagnostico.h>

namespace Diagnostico {
    void abrir();
    bool aberto();
    bool tratar(Menu::Acao acao);
    bool verificar();
    void desenhar();
}
