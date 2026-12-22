#pragma once
#include <core/Inatividade.h>

namespace Energia {
    struct Bateria {
        int mv;
        int nivel;
        bool valida() const { return nivel >= 0 && nivel <= 100; }
    };
    Bateria lerBateria();
    void atualizarCarga();
    void testarLed();
    bool testandoLed();
    bool indicadorVerde();
    const char* estadoCarga();
    extern Inatividade tempo;
    void iniciar();
    bool salvar();
    bool permitirEntrada(bool atividadeG0 = false);
}
