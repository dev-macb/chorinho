#pragma once
#include <core/interface/Acao.h>

namespace AppsGerenciar {
    void abrir();
    bool aberta();
    bool atualizar(bool visivel);
    bool tratar(Menu::Acao acao);
    void desenhar();
}
