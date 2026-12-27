#include "Conectividade.h"
#include "config/Preferencias.h"
#include <WiFi.h>
#include <esp_bt.h>

// O Arduino-ESP32 consulta este gancho antes de setup() para liberar a RAM do BLE.
extern "C" bool btInUse() { return true; }

namespace Conectividade {
    static const char* chave(Radio radio) {
        return radio == Radio::Wifi ? "wifi" : "ble";
    }

    bool configurarWifi(bool ligar) { return WiFi.mode(ligar ? WIFI_STA : WIFI_OFF); }

    bool configurarBle(bool ligar) {
        const auto estado = esp_bt_controller_get_status();
        if (ligar) {
            if (estado == ESP_BT_CONTROLLER_STATUS_ENABLED) return true;
            if (estado == ESP_BT_CONTROLLER_STATUS_IDLE) {
                esp_bt_controller_config_t config = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
                if (esp_bt_controller_init(&config) != ESP_OK) return false;
            }
            if (esp_bt_controller_enable(ESP_BT_MODE_BLE) == ESP_OK) return true;
            esp_bt_controller_deinit();
            return false;
        }
        if (estado == ESP_BT_CONTROLLER_STATUS_IDLE) return true;
        if (estado == ESP_BT_CONTROLLER_STATUS_ENABLED && esp_bt_controller_disable() != ESP_OK)
            return false;
        return esp_bt_controller_deinit() == ESP_OK;
    }

    bool ativo(Radio radio) {
        return radio == Radio::Wifi ? WiFi.getMode() != WIFI_OFF
            : esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_ENABLED;
    }

    struct Driver {
        bool ativo(Radio radio) { return Conectividade::ativo(radio); }
        bool aplicar(Radio radio, bool ligar) {
            const bool ok = radio == Radio::Wifi ? configurarWifi(ligar) : configurarBle(ligar);
            return ok && ativo(radio) == ligar;
        }
        bool salvar(Radio radio, bool ligar) {
            return Config::alterar([=](Config::Perfil& p) {
                (radio == Radio::Wifi ? p.wifi : p.ble) = ligar;
            });
        }
    };

    static Driver driver;
    static Resultado resultados[2] = {};

    void iniciar() {
        WiFi.persistent(false);
        for (Radio radio : {Radio::Wifi, Radio::Ble}) {
            const bool ligar = radio == Radio::Wifi ? Config::atual().wifi : Config::atual().ble;
            if (!driver.aplicar(radio, ligar)) {
                resultados[int(radio)] = Resultado::FalhaRadio;
                Serial.printf("Falha ao iniciar %s\n", chave(radio));
            }
        }
    }

    void alternar(Radio radio) {
        resultados[int(radio)] = alternar(driver, radio);
    }

    const char* aviso(Radio radio) {
        switch (resultados[int(radio)]) {
            case Resultado::FalhaRadio: return "Falha ao configurar rádio";
            case Resultado::FalhaGravacao: return "Falha ao salvar. Ação desfeita";
            case Resultado::FalhaReversao: return "Falha ao salvar e reverter";
            default: return "Enter: ligar / desligar";
        }
    }
}
