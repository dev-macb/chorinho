#pragma once
#include <core/Teclado.h>

namespace TecladoUsb {
    void iniciar();
    bool conectado();
    bool atualizarTeclas(const TecladoHid::Relatorio& estado);
}
