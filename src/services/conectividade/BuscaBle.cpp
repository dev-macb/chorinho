#include "BuscaBle.h"
#include "Conectividade.h"
#include <NimBLEDevice.h>
#include <Arduino.h>
#include <algorithm>
#include <atomic>

namespace BuscaBle {
    constexpr int emCurso = -1;
    constexpr uint32_t duracaoMs = 5000;
    static std::atomic<int> motivo{emCurso};
    static NimBLEScan* busca;
    static bool restaurar;
    static Estado estado = Estado::Falha;
    static std::vector<Dispositivo> dispositivos;

    class Eventos : public NimBLEScanCallbacks {
        void onScanEnd(const NimBLEScanResults&, int codigo) override { motivo.store(codigo); }
    };
    static Eventos eventos;

    static void restaurarRadio() {
        if (restaurar && !Conectividade::configurarBle(true))
            Serial.println("BLE: falha ao restaurar o rádio após a busca");
    }

    static void encerrar() {
        if (!busca) return;
        if (busca->isScanning()) busca->stop();
        if (!NimBLEDevice::deinit(true) && NimBLEDevice::isInitialized()) {
            Serial.println("BLE: falha ao encerrar o rádio após a busca");
            return;
        }
        busca = nullptr;
        restaurarRadio();
    }

    bool iniciar() {
        fechar();
        if (busca) return false;
        restaurar = Conectividade::ativo(Conectividade::Radio::Ble);
        if (restaurar && !Conectividade::configurarBle(false)) return false;
        if (!NimBLEDevice::init("Chorinho")) {
            restaurarRadio();
            return false;
        }

        busca = NimBLEDevice::getScan();
        busca->setScanCallbacks(&eventos);
        busca->setActiveScan(false);
        busca->setMaxResults(limite);
        motivo.store(emCurso);
        if (!busca->start(duracaoMs)) {
            encerrar();
            return false;
        }
        estado = Estado::Buscando;
        return true;
    }

    Estado atualizar() {
        const int codigo = motivo.load();
        if (estado != Estado::Buscando || codigo == emCurso) return estado;
        if (codigo == 0 || codigo == BLE_HS_ETIMEOUT) {
            // O callback de término publica o resultado depois do último anúncio.
            const auto encontrados = busca->getResults();
            dispositivos.reserve(encontrados.getCount());
            for (const auto* dispositivo : encontrados) {
                auto nome = dispositivo->getName();
                std::replace_if(nome.begin(), nome.end(), [](unsigned char c) { return c < 32 || c == 127; }, ' ');
                dispositivos.push_back({std::move(nome), dispositivo->getAddress().toString(), dispositivo->getRSSI()});
            }
            std::sort(dispositivos.begin(), dispositivos.end(), [](const Dispositivo& a, const Dispositivo& b) {
                if (a.temSinal() != b.temSinal()) return a.temSinal();
                if (a.rssi != b.rssi) return a.rssi > b.rssi;
                return a.endereco < b.endereco;
            });
            estado = Estado::Concluida;
        } else {
            Serial.printf("BLE: busca interrompida (%d)\n", codigo);
            estado = Estado::Falha;
        }
        encerrar();
        return estado;
    }

    void fechar() {
        encerrar();
        dispositivos.clear();
        estado = Estado::Falha;
    }

    const std::vector<Dispositivo>& resultados() { return dispositivos; }
}
