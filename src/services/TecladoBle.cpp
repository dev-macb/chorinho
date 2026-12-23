#include "TecladoBle.h"
#include "Conectividade.h"
// TinyUSB declara os enums HID antes das macros homônimas do NimBLE.
#include <tusb.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <atomic>
#include <Arduino.h>

namespace TecladoBle {
    static NimBLECharacteristic* entrada;
    static bool restaurar;
    static std::atomic<uint32_t> senha{0};
    static std::atomic<bool> autenticado{false};

    static std::atomic<bool> inscrito{false};

    class Eventos : public NimBLEServerCallbacks, public NimBLECharacteristicCallbacks {
        void onSubscribe(NimBLECharacteristic*, ble_gap_conn_desc*, uint16_t valor) override {
            inscrito.store((valor & 1) != 0);
        }

        void onConnect(NimBLEServer*, ble_gap_conn_desc* par) override {
            NimBLEDevice::startSecurity(par->conn_handle);
        }

        uint32_t onPassKeyRequest() override {
            const uint32_t valor = 100000 + esp_random() % 900000;
            senha.store(valor);
            return valor;
        }

        void onAuthenticationComplete(ble_gap_conn_desc* par) override {
            senha.store(0);
            const bool seguro = par->sec_state.encrypted && par->sec_state.authenticated;
            autenticado.store(seguro);
            if (!seguro) NimBLEDevice::getServer()->disconnect(par->conn_handle);
        }

        void onDisconnect(NimBLEServer*) override {
            inscrito.store(false);
            autenticado.store(false);
            senha.store(0);
        }
    };
    static Eventos eventos;

    bool abrir() {
        static uint8_t mapa[] = {TUD_HID_REPORT_DESC_KEYBOARD(HID_REPORT_ID(1))};
        // NimBLE inicializa o próprio controlador. Não grava mudanças na NVS do perfil.
        restaurar = Conectividade::ativo(Conectividade::Radio::Ble);
        if (restaurar && !Conectividade::configurarBle(false)) return false;
        NimBLEDevice::init("Chorinho");
        NimBLEDevice::setSecurityAuth(true, true, true);
        NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
        auto* servidor = NimBLEDevice::createServer();
        servidor->setCallbacks(&eventos, false);
        servidor->advertiseOnDisconnect(true);
        NimBLEHIDDevice hid(servidor);
        entrada = hid.inputReport(1);
        entrada->setCallbacks(&eventos);
        hid.outputReport(1);
        hid.manufacturer("Chorinho");
        hid.hidInfo(0, 2);
        hid.reportMap(mapa, sizeof mapa);
        hid.startServices();
        auto* anuncio = NimBLEDevice::getAdvertising();
        anuncio->setAppearance(HID_KEYBOARD);
        anuncio->addServiceUUID(hid.hidService()->getUUID());
        anuncio->setScanResponse(true);
        if (anuncio->start()) return true;
        fechar();
        return false;
    }

    bool conectado() {
        return entrada && autenticado.load() && inscrito.load();
    }

    uint32_t codigo() { return senha.load(); }

    bool atualizarTeclas(const TecladoHid::Relatorio& estado) {
        if (!conectado()) return false;
        entrada->notify(estado.data(), estado.size());
        return true;
    }

    void fechar() {
        if (!entrada) return;
        auto* servidor = NimBLEDevice::getServer();
        servidor->advertiseOnDisconnect(false);
        NimBLEDevice::stopAdvertising();
        if (servidor->getConnectedCount()) {
            delay(30);
            if (servidor->getConnectedCount())
                servidor->disconnect(servidor->getPeerInfo(size_t(0)).getConnHandle());
        }
        NimBLEDevice::deinit(true);
        entrada = nullptr;
        inscrito.store(false);
        senha.store(0);
        autenticado.store(false);
        if (restaurar) Conectividade::configurarBle(true);
    }
}
