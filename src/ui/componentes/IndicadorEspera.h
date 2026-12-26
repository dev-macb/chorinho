#pragma once

#include "ui/telas/abertura/Cachorro.h"
#include <Arduino.h>

class IndicadorEspera {
    uint32_t inicio = 0;
    bool ativo = false;

public:
    void desenhar() {
        if (!ativo) {
            ativo = Cachorro::iniciar(false);
            inicio = millis();
        }
        atualizar();
    }

    void atualizar() const {
        if (ativo) Cachorro::atualizar(millis() - inicio, 70, 1.0f);
    }

    void finalizar() {
        if (ativo) Cachorro::finalizar();
        ativo = false;
    }
};
