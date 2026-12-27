#pragma once
#include <stddef.h>
#include <stdint.h>

namespace Som {
    enum class Canal { Previa, Diagnostico, Aviso, Reprodutor, Apps };

    bool disponivel();
    bool iniciar();
    void suspenderParaCaptura();
    void restaurarAposCaptura();

    uint8_t volume();
    void definirVolume(uint8_t intensidade);
    uint8_t volume(Canal canal);
    void definirVolume(Canal canal, uint8_t intensidade);
    void parar(Canal canal);
    bool tocarTom(Canal canal, float frequencia, unsigned duracaoMs);

    unsigned filaReproducao();
    bool reproduzir(const int16_t* dados, size_t amostras, unsigned hz, bool stereo);
    bool reproduzir(const uint8_t* dados, size_t amostras, unsigned hz, bool stereo);
}
