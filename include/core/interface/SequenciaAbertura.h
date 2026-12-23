#pragma once

#include <stdint.h>

namespace Abertura {
    enum class Etapa { Banner, Invertido, Cachorro, Concluida };

    constexpr uint32_t inicioPiscada = 450;
    constexpr uint32_t fimPiscada = inicioPiscada + 130;
    constexpr uint32_t inicioCorrida = fimPiscada + 180;
    constexpr uint32_t tempoVolta = 1100;
    constexpr uint32_t duracao = inicioCorrida + 2 * tempoVolta;

    // Todos os tempos são em milissegundos desde o início da abertura.
    inline Etapa etapaEm(uint32_t tempo) {
        if (tempo < inicioPiscada) return Etapa::Banner;
        if (tempo < fimPiscada) return Etapa::Invertido;
        if (tempo < inicioCorrida) return Etapa::Banner;
        if (tempo < duracao) return Etapa::Cachorro;
        return Etapa::Concluida;
    }
}
