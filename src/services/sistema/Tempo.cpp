#include "Tempo.h"
#include "Relogio.h"
#include <M5Cardputer.h>
#include <Preferences.h>
#include <esp_timer.h>

namespace Tempo {
    Motor motor;
    static constexpr char chave[] = "relogio_v1";
    static constexpr int canal = 2;
    static Aviso tocando = Nenhum;
    static uint64_t proximaHora, inicio, proximoBip;

    uint64_t agora() { return uint64_t(esp_timer_get_time()) / 1000; }

    void iniciar() {
        Preferences prefs;
        if (!prefs.begin("chorinho", true)) return;
        Preferencias p;
        const size_t tamanho = prefs.isKey(chave) ? prefs.getBytesLength(chave) : 0;
        if (tamanho == sizeof p && prefs.getBytes(chave, &p, sizeof p) == sizeof p && p.validas())
            motor.config = p;
        else if (tamanho == sizeof(PreferenciasV1)) {
            PreferenciasV1 anterior;
            if (prefs.getBytes(chave, &anterior, sizeof anterior) == sizeof anterior) {
                p = anterior.migrar();
                if (p.validas()) motor.config = p;
            }
        }
        prefs.end();
    }

    bool salvar(const Preferencias& config) {
        Preferences prefs;
        if (!config.validas() || !prefs.begin("chorinho", false)) return false;
        const bool ok = prefs.putBytes(chave, &config, sizeof config) == sizeof config;
        prefs.end();
        if (ok) motor.config = config;
        return ok;
    }

    void dispensar(bool adiar) {
        motor.dispensar(motor.aviso(), adiar, agora());
        if (tocando != Nenhum) M5Cardputer.Speaker.stop(canal);
        tocando = Nenhum;
    }

    void atualizar() {
        const auto t = agora();
        motor.atualizar(t);
        if (t >= proximaHora) {
            proximaHora = t + 500;
            tm data = {};
            if (Relogio::ler(data)) motor.verificarHora(data);
        }
    }

    void tocarAviso() {
        const auto aviso = motor.aviso();
        if (aviso == Nenhum) return;
        const auto t = agora();
        if (aviso != tocando) {
            tocando = aviso;
            inicio = proximoBip = t;
        }
        if (t >= proximoBip && t - inicio < (aviso == FimFoco ? 2000u : 20000u)) {
            proximoBip = t + 1000;
            auto& som = M5Cardputer.Speaker;
            if (som.getVolume() && som.begin()) {
                som.setChannelVolume(canal, 90);
                som.tone(784, 220, canal, true);
            }
        }
    }
}
