#pragma once
#include <core/interface/MenuPrincipal.h>

namespace RedesWifi {
    bool aberta();
    void abrir();
    void fechar();
    void ocultar();
    bool atualizar(bool primeiroPlano = true);
    bool tratar(Menu::Acao acao);
    void desenhar();
}
