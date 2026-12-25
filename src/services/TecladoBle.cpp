#include "TecladoBle.h"
#include "Conectividade.h"
// TinyUSB declara os enums HID antes das macros homônimas do NimBLE.
#include <tusb.h>
#include <USB.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <atomic>
#include <Arduino.h>

namespace TecladoBle {
    static constexpr char nome[] = "Chorinho";
    static NimBLECharacteristic* entrada;
    static bool restaurar;
    static std::atomic<Estado> etapa{Estado::Anunciando};
    static std::atomic<uint16_t> conexao{BLE_HS_CONN_HANDLE_NONE};
    static std::atomic<uint32_t> codigo{0};
    static std::atomic<bool> suspenso{false};

    class Eventos : public NimBLEServerCallbacks, public NimBLECharacteristicCallbacks {
        bool autenticado = false;
        bool inscrito = false;

        void onConnect(NimBLEServer* servidor, NimBLEConnInfo& par) override {
            if (suspenso.load()) {
                servidor->disconnect(par);
                return;
            }
            autenticado = inscrito = false;
            conexao.store(par.getConnHandle());
            etapa.store(Estado::Pareando);
            Serial.println("BLE: conexão aberta, iniciando segurança");
            int erro = 0;
            if (!NimBLEDevice::startSecurity(par.getConnHandle(), &erro)) {
                Serial.printf("BLE: falha ao iniciar segurança (%d)\n", erro);
                etapa.store(Estado::FalhaPareamento);
                servidor->disconnect(par);
            }
        }

        void onPassKeyEntry(NimBLEConnInfo&) override {
            etapa.store(Estado::DigitarCodigo);
            Serial.println("BLE: aguardando código no Cardputer");
        }

        uint32_t onPassKeyDisplay() override {
            const uint32_t pin = esp_random() % 1000000u;
            codigo.store(pin);
            etapa.store(Estado::MostrarCodigo);
            Serial.println("BLE: aguardando código no outro dispositivo");
            return pin;
        }

        void onConfirmPassKey(NimBLEConnInfo&, uint32_t pin) override {
            codigo.store(pin);
            etapa.store(Estado::CompararCodigo);
            Serial.println("BLE: aguardando confirmação do código");
        }

        void onAuthenticationComplete(NimBLEConnInfo& par) override {
            autenticado = par.isEncrypted() && par.isAuthenticated();
            Serial.printf("BLE: segurança concluída (criptografia=%d, autenticação=%d, vínculo=%d)\n",
                          par.isEncrypted(), par.isAuthenticated(), par.isBonded());
            if (!autenticado) {
                etapa.store(Estado::FalhaPareamento);
                Serial.println("BLE: vínculo sem criptografia ou autenticação");
                NimBLEDevice::getServer()->disconnect(par);
                return;
            }
            etapa.store(inscrito ? Estado::Pronto : Estado::Preparando);
            Serial.println("BLE: conexão autenticada");
        }

        void onSubscribe(NimBLECharacteristic*, NimBLEConnInfo&, uint16_t valor) override {
            inscrito = (valor & 1) != 0;
            if (autenticado) etapa.store(inscrito ? Estado::Pronto : Estado::Preparando);
            if (inscrito) Serial.println("BLE: dispositivo inscrito no teclado HID");
        }

        void onDisconnect(NimBLEServer* servidor, NimBLEConnInfo&, int motivo) override {
            conexao.store(BLE_HS_CONN_HANDLE_NONE);
            etapa.store(autenticado ? Estado::Anunciando : Estado::FalhaPareamento);
            Serial.printf("BLE: conexão encerrada (motivo=0x%X, autenticado=%d, inscrito=%d)\n",
                          unsigned(motivo), autenticado, inscrito);
            autenticado = inscrito = false;
            if (!suspenso.load()) servidor->startAdvertising();
        }
    };
    static Eventos eventos;

    static void restaurarRadio() {
        if (restaurar && !Conectividade::configurarBle(true))
            Serial.println("BLE: falha ao restaurar o rádio");
    }

    bool abrir() {
        static uint8_t mapa[] = {TUD_HID_REPORT_DESC_KEYBOARD(HID_REPORT_ID(1))};
        if (entrada) {
            fechar();
            if (entrada) return false;
        }
        restaurar = Conectividade::ativo(Conectividade::Radio::Ble);
        if (restaurar && !Conectividade::configurarBle(false)) return false;
        if (!NimBLEDevice::init(nome)) {
            Serial.println("BLE: falha ao inicializar NimBLE");
            restaurarRadio();
            return false;
        }
        etapa.store(Estado::Anunciando);
        conexao.store(BLE_HS_CONN_HANDLE_NONE);
        suspenso.store(false);
        NimBLEDevice::setSecurityAuth(true, true, true);
        NimBLEDevice::setSecurityIOCap(BLE_HS_IO_KEYBOARD_DISPLAY);
        constexpr uint8_t chaves = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
        NimBLEDevice::setSecurityInitKey(chaves);
        NimBLEDevice::setSecurityRespKey(chaves);
        auto* servidor = NimBLEDevice::createServer();
        servidor->setCallbacks(&eventos, false);
        servidor->advertiseOnDisconnect(false);
        NimBLEHIDDevice hid(servidor);
        entrada = hid.getInputReport(1);
        entrada->setCallbacks(&eventos);
        const TecladoHid::Relatorio vazio{};
        const uint8_t leds = 0;
        entrada->setValue(vazio.data(), vazio.size());
        hid.getOutputReport(1)->setValue(&leds, sizeof leds);
        hid.setManufacturer(nome);
        // Reutiliza a identificação USB já configurada para este hardware.
        hid.setPnp(2, USB.VID(), USB.PID(), USB.firmwareVersion());
        hid.setHidInfo(0, 2);
        hid.setReportMap(mapa, sizeof mapa);

        auto* anuncio = NimBLEDevice::getAdvertising();
        if (anuncio->setName(nome) && anuncio->setAppearance(HID_KEYBOARD) &&
            anuncio->addServiceUUID(hid.getHidService()->getUUID()) && anuncio->start()) {
            Serial.println("BLE: anunciando teclado Chorinho");
            return true;
        }
        Serial.println("BLE: falha ao iniciar anúncio HID");
        fechar();
        return false;
    }

    Estado estado() { return etapa.load(); }
    uint32_t codigoVisivel() { return codigo.load(); }

    bool suspender() {
        if (!entrada || estado() != Estado::Pronto) return false;
        suspenso.store(true);
        NimBLEDevice::stopAdvertising();
        return true;
    }

    bool retomar() {
        if (!entrada) return false;
        suspenso.store(false);
        return conexao.load() != BLE_HS_CONN_HANDLE_NONE || NimBLEDevice::getAdvertising()->start();
    }

    template<class Resposta>
    static void responder(Estado anterior, Resposta resposta) {
        const auto identificador = conexao.load();
        if (identificador == BLE_HS_CONN_HANDLE_NONE || !etapa.compare_exchange_strong(anterior, Estado::Pareando))
            return;
        auto* servidor = NimBLEDevice::getServer();
        const auto par = servidor->getPeerInfoByHandle(identificador);
        if (etapa.load() != Estado::Pareando) return;
        if (par.getConnHandle() == identificador && resposta(par)) return;
        Serial.println("BLE: não foi possível responder ao pareamento");
        anterior = Estado::Pareando;
        if (etapa.compare_exchange_strong(anterior, Estado::FalhaPareamento)) servidor->disconnect(identificador);
    }

    void enviarCodigo(uint32_t pin) {
        responder(Estado::DigitarCodigo, [pin](const NimBLEConnInfo& par) {
            return NimBLEDevice::injectPassKey(par, pin);
        });
    }

    void confirmarCodigo(bool aceito) {
        responder(Estado::CompararCodigo, [aceito](const NimBLEConnInfo& par) {
            return NimBLEDevice::injectConfirmPasskey(par, aceito);
        });
    }

    bool atualizarTeclas(const TecladoHid::Relatorio& teclas) {
        const auto identificador = conexao.load();
        if (!entrada || identificador == BLE_HS_CONN_HANDLE_NONE || estado() != Estado::Pronto) return false;
        entrada->setValue(teclas.data(), teclas.size());
        return entrada->notify(teclas.data(), teclas.size(), identificador);
    }

    void fechar() {
        if (!entrada) return;
        suspenso.store(true);
        NimBLEDevice::stopAdvertising();
        // Dá tempo para o último relatório de soltura antes de encerrar o enlace.
        if (estado() == Estado::Pronto) delay(30);
        if (!NimBLEDevice::deinit(true) && NimBLEDevice::isInitialized()) {
            Serial.println("BLE: falha ao encerrar NimBLE");
            return;
        }
        entrada = nullptr;
        conexao.store(BLE_HS_CONN_HANDLE_NONE);
        etapa.store(Estado::Anunciando);
        restaurarRadio();
    }
}
