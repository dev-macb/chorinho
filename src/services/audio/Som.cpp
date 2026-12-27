#include "Som.h"
#include <M5Cardputer.h>

namespace Som {
    static bool suspenso;

    bool disponivel() { return M5Cardputer.Speaker.isEnabled(); }
    bool iniciar() { return !suspenso && M5Cardputer.Speaker.begin(); }

    void suspenderParaCaptura() {
        suspenso = true;
        M5Cardputer.Speaker.end();
    }

    void restaurarAposCaptura() {
        suspenso = false;
        iniciar();
    }

    uint8_t volume() { return M5Cardputer.Speaker.getVolume(); }
    void definirVolume(uint8_t intensidade) { M5Cardputer.Speaker.setVolume(intensidade); }
    uint8_t volume(Canal canal) { return M5Cardputer.Speaker.getChannelVolume(int(canal)); }
    void definirVolume(Canal canal, uint8_t intensidade) {
        M5Cardputer.Speaker.setChannelVolume(int(canal), intensidade);
    }
    void parar(Canal canal) { M5Cardputer.Speaker.stop(int(canal)); }
    bool tocarTom(Canal canal, float frequencia, unsigned duracaoMs) {
        return !suspenso && M5Cardputer.Speaker.tone(frequencia, duracaoMs, int(canal), true);
    }

    unsigned filaReproducao() {
        return M5Cardputer.Speaker.isPlaying(int(Canal::Reprodutor));
    }

    bool reproduzir(const int16_t* dados, size_t amostras, unsigned hz, bool stereo) {
        return !suspenso && M5Cardputer.Speaker.playRaw(dados, amostras, hz, stereo, 1, int(Canal::Reprodutor));
    }

    bool reproduzir(const uint8_t* dados, size_t amostras, unsigned hz, bool stereo) {
        return !suspenso && M5Cardputer.Speaker.playRaw(dados, amostras, hz, stereo, 1, int(Canal::Reprodutor));
    }
}
