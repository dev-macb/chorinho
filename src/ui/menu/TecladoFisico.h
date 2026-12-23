#pragma once
#include <core/Teclado.h>

namespace TecladoFisico {
    void abrir(TecladoHid::Modo modo);
    void fechar();
    bool aberto();
    bool atualizar();
    void desenhar();
}
