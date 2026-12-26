#pragma once
#include <core/teclado/Teclado.h>

namespace TecladoFisico {
    void abrir(TecladoHid::Modo modo);
    void fechar();
    void suspender();
    void retomar();
    bool aberto();
    bool atualizar(bool visivel = true);
    void desenhar();
}
