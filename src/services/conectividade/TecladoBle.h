#pragma once
#include <cstdint>
#include <core/teclado/Teclado.h>

namespace TecladoBle {
    bool abrir();
    void fechar();
    bool conectado();
    uint32_t codigo();
    bool atualizarTeclas(const TecladoHid::Relatorio& estado);
}
