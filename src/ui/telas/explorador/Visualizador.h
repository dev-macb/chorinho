#pragma once
#include <stdint.h>

namespace Visualizador {
    bool suportado();
    void iniciar(uint64_t tamanho, bool script = false);
    bool iniciarSimulacao();
    void pararSimulacao();
    bool simulando();
    bool atualizarSimulacao(bool visivel = true);
    bool mover(bool avancar);
    bool carregar();
    void desenhar(bool mostrarUsb);
    void liberar();
}
