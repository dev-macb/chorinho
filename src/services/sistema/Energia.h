#pragma once
#include <core/energia/Inatividade.h>

namespace Energia {
    struct Bateria {
        int mv;
        int nivel;
        bool valida() const { return nivel >= 0 && nivel <= 100; }
    };
    Bateria lerBateria();
    void atualizarCarga();
    void indicarSimulacao(bool ativa);
    bool indicadorVerde();
    const char* estadoCarga();
    extern Inatividade tempo;
    void iniciar();
    bool permitirEntrada(bool atividadeG0 = false);
}
