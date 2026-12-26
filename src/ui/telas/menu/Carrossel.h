#pragma once
#include <core/interface/MenuPrincipal.h>

namespace Menu {
    // Desenha o menu principal inteiro, sem transição.
    void desenharPrincipal(const Estado& estado);
    // Troca os nomes e começa a transição até a categoria selecionada.
    void navegarPrincipal(const Estado& estado);
    // Avança a transição e o ícone selecionado. Chame a cada volta do laço no menu principal.
    void animarPrincipal();
}
