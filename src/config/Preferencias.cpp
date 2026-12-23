#include "Preferencias.h"
#include <config/PerfilJson.h>
#include <Preferences.h>

namespace Config {
    static Perfil perfil;
    static constexpr char espaco[] = "chorinho";
    static constexpr char chave[] = "perfil";

    const Perfil& atual() { return perfil; }

    void iniciar() {
        Preferences prefs;
        if (!prefs.begin(espaco, false)) {
            Serial.println("Falha ao abrir preferencias");
            return;
        }
        if (prefs.isKey(chave)) {
            if (!ler(prefs.getString(chave, "").c_str(), perfil))
                Serial.println("Perfil invalido. Usando padroes.");
        } else {
            // Mantém os ajustes de versões anteriores até o primeiro salvamento.
            Perfil antigo;
            antigo.brilho = prefs.getUChar("brilho", brilhoInicial);
            antigo.volume = prefs.getUChar("volume", volumeInicial);
            antigo.inatividade = prefs.getUShort("inatividade", 0);
            antigo.wifi = prefs.getBool("wifi", false);
            antigo.ble = prefs.getBool("ble", false);
            if (valido(antigo)) perfil = antigo;
        }
        prefs.end();
    }

    bool salvar(const Perfil& novo) {
        std::string texto;
        if (!escrever(novo, texto)) return false;
        Preferences prefs;
        if (!prefs.begin(espaco, false)) return false;
        const bool ok = prefs.putString(chave, texto.c_str()) == texto.size();
        prefs.end();
        if (ok) perfil = novo;
        return ok;
    }

    bool restaurar() {
        Preferences prefs;
        if (!prefs.begin(espaco, false)) return false;
        const bool ok = prefs.clear();
        prefs.end();
        return ok;
    }
}
