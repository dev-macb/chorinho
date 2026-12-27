#pragma once
#include <core/interface/MenuPrincipal.h>

namespace RedesWifi {
    bool aberta();
    void abrir();
    void fechar();
    void ocultar();
    // O bloqueio descarta a senha em digitação.
    void suspender();
    void retomar();
    bool digitando();
    bool editar();
    bool atualizar(bool primeiroPlano = true);
    bool tratar(Menu::Acao acao);
    void desenhar();
}
