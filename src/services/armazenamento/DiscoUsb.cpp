#include "DiscoUsb.h"
#include "AcessoUsbSD.h"
#include <USBMSC.h>
#include <tusb.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <mutex>

namespace DiscoUsb {
    // Registra o descritor junto de CDC e HID antes de iniciar o USB.
    static USBMSC disco;
    static std::mutex acesso;
    static constexpr uint32_t tamanhoSetor = 512;
    static uint32_t setores;
    static std::atomic<bool> compartilhado{false};
    static uint8_t setor[tamanhoSetor];

    static int32_t transferir(uint32_t lba, uint32_t deslocamento, uint8_t* dados,
                              uint32_t tamanho, bool escrita) {
        std::lock_guard<std::mutex> trava(acesso);
        const uint64_t inicio = uint64_t(lba) * tamanhoSetor + deslocamento;
        if (!compartilhado || inicio + tamanho > uint64_t(setores) * tamanhoSetor) return -1;
        lba = inicio / tamanhoSetor;
        deslocamento = inicio % tamanhoSetor;
        uint32_t restante = tamanho;
        using namespace Cartao::AcessoUsb;
        while (restante) {
            uint32_t bytes;
            if (!deslocamento && restante >= tamanhoSetor) {
                const auto blocos = restante / tamanhoSetor;
                if (!(escrita ? gravar(lba, dados, blocos) : ler(lba, dados, blocos))) return -1;
                bytes = blocos * tamanhoSetor;
                lba += blocos;
            } else {
                bytes = std::min(restante, tamanhoSetor - deslocamento);
                if (!ler(lba, setor, 1)) return -1;
                if (escrita) {
                    memcpy(setor + deslocamento, dados, bytes);
                    if (!gravar(lba, setor, 1)) return -1;
                } else {
                    memcpy(dados, setor + deslocamento, bytes);
                }
                ++lba;
                deslocamento = 0;
            }
            dados += bytes;
            restante -= bytes;
        }
        return tamanho;
    }

    static void liberar() {
        disco.mediaPresent(false);
        Cartao::AcessoUsb::desmontar();
        compartilhado = false;
    }

    bool fechar() {
        std::lock_guard<std::mutex> trava(acesso);
        if (!compartilhado) return true;
        const bool sincronizado = Cartao::AcessoUsb::sincronizar();
        liberar();
        return sincronizado;
    }

    static bool iniciarParar(uint8_t, bool iniciar, bool ejetar) {
        if (iniciar || !ejetar) return ativo();
        std::lock_guard<std::mutex> trava(acesso);
        if (!compartilhado) return true;
        if (!Cartao::AcessoUsb::sincronizar()) return false;
        liberar();
        return true;
    }

    bool abrir() {
        std::lock_guard<std::mutex> trava(acesso);
        if (compartilhado) return true;
        setores = Cartao::AcessoUsb::montar();
        if (!setores) return false;
        disco.vendorID("Chorinho");
        disco.productID("Cartao microSD");
        disco.productRevision("1.0");
        disco.onStartStop(iniciarParar);
        disco.onRead([](uint32_t lba, uint32_t offset, void* dados, uint32_t tamanho) {
            return transferir(lba, offset, static_cast<uint8_t*>(dados), tamanho, false);
        });
        disco.onWrite([](uint32_t lba, uint32_t offset, uint8_t* dados, uint32_t tamanho) {
            return transferir(lba, offset, dados, tamanho, true);
        });
        if (!disco.begin(setores, tamanhoSetor)) {
            Cartao::AcessoUsb::desmontar();
            return false;
        }
        compartilhado = true;
        disco.mediaPresent(true);
        return true;
    }

    bool ativo() { return compartilhado.load(); }
    bool conectado() { return tud_mounted(); }

    static bool sincronizar() {
        std::lock_guard<std::mutex> trava(acesso);
        return compartilhado && Cartao::AcessoUsb::sincronizar();
    }
}

// O Arduino-ESP32 2.x encaminha SYNCHRONIZE CACHE para um callback que
// rejeita o comando. Preserve o callback original para os demais comandos.
extern "C" int32_t __real_tud_msc_scsi_cb(uint8_t, const uint8_t*, void*, uint16_t);
extern "C" int32_t __wrap_tud_msc_scsi_cb(uint8_t lun, const uint8_t* comando,
                                         void* dados, uint16_t tamanho) {
    constexpr uint8_t sincronizarCache10 = 0x35;
    constexpr uint8_t sincronizarCache16 = 0x91;
    if (lun == 0 && (comando[0] == sincronizarCache10 || comando[0] == sincronizarCache16)) {
        if (DiscoUsb::sincronizar()) return 0;
        tud_msc_set_sense(lun, SCSI_SENSE_NOT_READY, 0x04, 0);
        return -1;
    }
    return __real_tud_msc_scsi_cb(lun, comando, dados, tamanho);
}
