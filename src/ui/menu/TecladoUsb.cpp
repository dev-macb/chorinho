#include "TecladoUsb.h"
#include <USBHIDKeyboard.h>
// A biblioteca do Cardputer define os códigos físicos destas teclas.
#undef KEY_BACKSPACE
#undef KEY_TAB
#undef KEY_LEFT_CTRL
#undef KEY_LEFT_SHIFT
#undef KEY_LEFT_ALT
#include "ui/componentes/Texto.h"
#include <tusb.h>

namespace TecladoUsb {
    // O descritor deve ser registrado antes do início do USB pelo Arduino.
    static USBHIDKeyboard teclado;
    static bool ativo, conectado, aguardando;
    static KeyReport anterior{};

    void iniciar() { teclado.begin(); }
    bool aberto() { return ativo; }

    void abrir() {
        ativo = aguardando = true;
        conectado = tud_mounted();
        anterior = {};
    }

    void fechar() {
        if (!ativo) return;
        ativo = false;
        teclado.releaseAll();
    }

    bool atualizar() {
        auto& fisico = M5Cardputer.Keyboard;
        const auto& teclas = fisico.keysState();
        if (teclas.fn && teclas.del) {
            fechar();
            return true;
        }
        if (conectado != bool(tud_mounted())) {
            conectado = tud_mounted();
            aguardando = true;
            anterior = {};
            return true;
        }
        if (!conectado) return false;
        if (aguardando) {
            if (fisico.isPressed()) return false;
            aguardando = false;
            teclado.releaseAll();
            return true;
        }
        KeyReport atual{};
        atual.modifiers = teclas.modifiers;
        for (size_t i = 0; i < teclas.hid_keys.size() && i < sizeof atual.keys; ++i) {
            auto tecla = teclas.hid_keys[i];
            if (teclas.fn) {
                switch (tecla) {
                    case HID_KEY_COMMA: tecla = HID_KEY_ARROW_LEFT; break;
                    case HID_KEY_SLASH: tecla = HID_KEY_ARROW_RIGHT; break;
                    case HID_KEY_SEMICOLON: tecla = HID_KEY_ARROW_UP; break;
                    case HID_KEY_PERIOD: tecla = HID_KEY_ARROW_DOWN; break;
                    case HID_KEY_GRAVE: tecla = HID_KEY_ESCAPE; break;
                }
            }
            atual.keys[i] = tecla;
        }
        if (memcmp(&atual, &anterior, sizeof atual)) {
            teclado.sendReport(&atual);
            anterior = atual;
        }
        return false;
    }

    void desenhar() {
        using namespace Menu;
        cabecalho("Teclado USB");
        escrever(!conectado ? "Aguardando USB" : aguardando ? "Solte as teclas" : "Teclado ativo",
                 120, 38, 224, conectado && !aguardando ? Tema::ativo : Tema::titulo, 1.5f);
        escrever(conectado ? "Fn + setas para navegar" : "Conecte um cabo de dados",
                 120, 74, 224, Tema::secundario);
        dica("Fn + Backspace: voltar");
    }
}
