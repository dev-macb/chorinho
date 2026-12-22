#include "Energia.h"
#include <M5Cardputer.h>
#include <Preferences.h>

namespace Energia {
    Inatividade tempo;
    static uint8_t brilhoAnterior;

    Bateria lerBateria() {
        // O driver limita o percentual mesmo quando o ADC retorna zero.
        const int mv = M5Cardputer.Power.getBatteryVoltage();
        return {mv, mv >= 2600 && mv <= 4400 ? M5Cardputer.Power.getBatteryLevel() : -1};
    }

    void iniciar() {
        Preferences prefs;
        if (prefs.begin("chorinho", true)) {
            tempo.carregar(prefs.getUShort("inatividade", 0));
            prefs.end();
        } else {
            Serial.println("Falha ao ler tempo de inatividade");
        }
        tempo.atualizar(millis(), true);
    }

    bool salvar() {
        if (!tempo.alterado()) return true;
        Preferences prefs;
        if (!prefs.begin("chorinho", false)) return false;
        const bool ok = prefs.putUShort("inatividade", tempo.valor().segundos) == sizeof(uint16_t);
        prefs.end();
        if (ok) tempo.confirmar();
        return ok;
    }

    bool permitirEntrada() {
        auto& tela = M5Cardputer.Display;
        using Evento = Inatividade::Evento;
        switch (tempo.atualizar(millis(), M5Cardputer.Keyboard.isPressed() != 0)) {
            case Evento::Apagar:
                brilhoAnterior = tela.getBrightness();
                tela.setBrightness(0);
                return false;
            case Evento::Acordar:
                tela.setBrightness(brilhoAnterior);
                return false;
            case Evento::Ignorar: return false;
            case Evento::Normal: return true;
        }
        return false;
    }
}
