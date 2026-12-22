#include "Ajustes.h"
#include <Preferences.h>
#include <M5Cardputer.h>

namespace Ajustes {
    Ajuste brilho(5, 80);
    Ajuste volume(0, 30);
    constexpr char espaco[] = "chorinho";
    constexpr int canalPrevia = 0;

    static void aplicar(const Ajuste& ajuste) {
        if (&ajuste == &volume) M5Cardputer.Speaker.setVolume(volume.intensidade());
        else M5Cardputer.Display.setBrightness(brilho.intensidade());
    }

    bool restaurarPadroes() {
        Preferences prefs;
        if (!prefs.begin(espaco, false)) return false;
        const bool ok = prefs.clear();
        prefs.end();
        return ok;
    }

    void iniciar() {
        Preferences prefs;
        if (prefs.begin(espaco, false)) {
            brilho.carregar(prefs.getUChar("brilho", brilho.percentual()));
            volume.carregar(prefs.getUChar("volume", volume.percentual()));
            prefs.end();
        } else {
            Serial.println("Falha ao abrir preferencias");
        }
        aplicar(brilho);
        aplicar(volume);
    }

    bool ajustar(Ajuste& ajuste, bool aumentar) {
        const int anterior = ajuste.percentual();
        ajuste.ajustar(aumentar);
        if (anterior == ajuste.percentual()) return true;
        aplicar(ajuste);
        if (&ajuste != &volume) return true;
        auto& som = M5Cardputer.Speaker;
        if (!volume.percentual()) {
            som.stop(canalPrevia);
            return true;
        }
        return som.begin() && som.tone(660, 90, canalPrevia, true);
    }

    bool salvar(Ajuste& ajuste) {
        if (&ajuste == &volume) M5Cardputer.Speaker.stop(canalPrevia);
        if (!ajuste.alterado()) return true;
        Preferences prefs;
        if (!prefs.begin(espaco, false)) return false;
        const char* chave = &ajuste == &volume ? "volume" : "brilho";
        const bool gravado = prefs.putUChar(chave, ajuste.percentual()) == 1;
        prefs.end();
        if (gravado) ajuste.confirmar();
        return gravado;
    }

    void cancelar(Ajuste& ajuste) {
        if (&ajuste == &volume) M5Cardputer.Speaker.stop(canalPrevia);
        ajuste.cancelar();
        aplicar(ajuste);
    }
}
