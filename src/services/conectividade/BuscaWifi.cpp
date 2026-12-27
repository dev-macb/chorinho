#include "BuscaWifi.h"
#include "Conectividade.h"
#include <WiFi.h>
#include <esp_wifi.h>

namespace BuscaWifi {
    constexpr uint32_t prazoCancelamentoMs = 100;
    static bool buscando;
    static bool restaurar;
    static Estado estado = Estado::Falha;
    static std::vector<Wifi::Rede> redes;

    static Wifi::Autenticacao traduzir(wifi_auth_mode_t modo) {
        using Wifi::Autenticacao;
        switch (modo) {
            case WIFI_AUTH_OPEN: return Autenticacao::Aberta;
            case WIFI_AUTH_WEP: return Autenticacao::Wep;
            case WIFI_AUTH_WPA_PSK: return Autenticacao::Wpa;
            case WIFI_AUTH_WPA2_PSK: return Autenticacao::Wpa2;
            case WIFI_AUTH_WPA_WPA2_PSK: return Autenticacao::WpaWpa2;
            case WIFI_AUTH_WPA3_PSK: return Autenticacao::Wpa3;
            case WIFI_AUTH_WPA2_WPA3_PSK: return Autenticacao::Wpa2Wpa3;
            case WIFI_AUTH_WPA2_ENTERPRISE:
            case WIFI_AUTH_WPA3_ENT_192: return Autenticacao::Corporativa;
            default: return Autenticacao::Outra;
        }
    }

    static void encerrar() {
        if (!buscando) return;
        buscando = false;
        if (WiFi.scanComplete() == WIFI_SCAN_RUNNING) {
            // Desligar o rádio antes do evento de término deixaria o SDK preso no estado de busca.
            esp_wifi_scan_stop();
            const uint32_t inicio = millis();
            while (WiFi.scanComplete() == WIFI_SCAN_RUNNING && millis() - inicio < prazoCancelamentoMs) delay(1);
        }
        WiFi.scanDelete();
        if (restaurar && !Conectividade::configurarWifi(false))
            Serial.println("Wi-Fi: falha ao desligar o rádio após a busca");
    }

    bool iniciar() {
        fechar();
        restaurar = !Conectividade::ativo(Conectividade::Radio::Wifi);
        buscando = true;
        if (!Conectividade::configurarWifi(true) || WiFi.scanNetworks(true) == WIFI_SCAN_FAILED) {
            encerrar();
            return false;
        }
        estado = Estado::Buscando;
        return true;
    }

    Estado atualizar() {
        if (!buscando) return estado;
        const int total = WiFi.scanComplete();
        if (total == WIFI_SCAN_RUNNING) return estado;
        if (total >= 0) {
            redes.reserve(total);
            // O SDK numera os resultados com 8 bits.
            for (int i = 0; i < total && i <= UINT8_MAX; ++i)
                redes.push_back({WiFi.SSID(i).c_str(), int(WiFi.RSSI(i)), unsigned(WiFi.channel(i)),
                                 traduzir(WiFi.encryptionType(i))});
            Wifi::organizar(redes);
            estado = Estado::Concluida;
        } else {
            Serial.println("Wi-Fi: busca interrompida");
            estado = Estado::Falha;
        }
        encerrar();
        return estado;
    }

    void fechar() {
        encerrar();
        std::vector<Wifi::Rede>().swap(redes);
        estado = Estado::Falha;
    }

    const std::vector<Wifi::Rede>& resultados() { return redes; }
}
