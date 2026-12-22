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
    enum class CorLed { Verde, Azul };
    void indicarSimulacao(bool ativa);
    void testarLed(CorLed cor = CorLed::Verde);
    bool testandoLed();
    bool testandoAzul();
    bool indicadorVerde();
    const char* estadoCarga();
    extern Inatividade tempo;
    void iniciar();
    bool salvar();
    bool permitirEntrada(bool atividadeG0 = false);
}
