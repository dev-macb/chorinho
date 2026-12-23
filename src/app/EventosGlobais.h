#pragma once
#include <core/interface/Acao.h>

namespace EventosGlobais {
    enum class Resultado { Menu, Consumido, Restaurar };

    Resultado iniciar();
    Resultado atualizar(Menu::Acao& anterior, Menu::Acao (*lerTeclado)());
    bool permitirEntrada();
    void prepararTela(bool mostrarStatus);
    void restaurarStatus();
    void atualizarCabecalho(bool principal);
}
