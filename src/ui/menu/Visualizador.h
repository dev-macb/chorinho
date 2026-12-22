#pragma once
#include <stdint.h>

namespace Visualizador {
    bool suportado();
    void iniciar(uint64_t tamanho);
    bool mover(bool avancar);
    bool carregar();
    void desenhar();
    void liberar();
}
