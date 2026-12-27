#include "TecladoUsb.h"
#include <USBHIDKeyboard.h>
#include <tusb.h>

namespace TecladoUsb {
    // A construção global registra o descritor antes de USB.begin().
    static USBHIDKeyboard teclado;
    static USBHID hid;

    void iniciar() { teclado.begin(); }
    bool conectado() { return tud_mounted() && !tud_suspended(); }

    bool atualizarTeclas(const TecladoHid::Relatorio& estado) {
        return hid.ready() && hid.SendReport(HID_REPORT_ID_KEYBOARD, estado.data(), estado.size());
    }
}
