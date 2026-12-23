#pragma once
#include <core/interface/Acao.h>

namespace FerramentaRelogio {
    void abrir();
    bool aberta();
    bool tratar(Menu::Acao acao);
    void atualizar();
    void desenhar();
    void desenharAviso();
}
