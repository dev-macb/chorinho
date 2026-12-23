#pragma once

namespace Conectividade {
    enum class Radio { Wifi, Ble };
    enum class Resultado { Ok, FalhaRadio, FalhaGravacao, FalhaReversao };

    template<class Driver>
    Resultado alternar(Driver& driver, Radio radio) {
        const bool anterior = driver.ativo(radio);
        if (!driver.aplicar(radio, !anterior)) return Resultado::FalhaRadio;
        if (driver.salvar(radio, !anterior)) return Resultado::Ok;
        return driver.aplicar(radio, anterior) ? Resultado::FalhaGravacao : Resultado::FalhaReversao;
    }
}
