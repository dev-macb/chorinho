#pragma once
#include "Texto.h"
#include <core/EntradaTexto.h>

namespace Menu {
    template<size_t N>
    class CampoTexto {
        uint64_t anteriores = 0;
        static uint64_t teclas() {
            uint64_t mapa = 0;
            for (auto p : M5Cardputer.Keyboard.keyList())
                mapa |= uint64_t(1) << (p.y * 14 + p.x);
            return mapa;
        }
    public:
        enum Resultado { Nenhum, Alterado, Confirmar, Cancelar, Limite };
        EntradaTexto<N> entrada;
        void abrir(const char* inicial) {
            entrada.iniciar(inicial);
            anteriores = teclas();
        }
        Resultado ler() {
            auto& teclado = M5Cardputer.Keyboard;
            const auto mapa = teclas();
            const auto novas = mapa & ~anteriores;
            anteriores = mapa;
            if (!novas) return Nenhum;
            bool mudou = false;
            for (auto p : teclado.keyList()) {
                if (!(novas & (uint64_t(1) << (p.y * 14 + p.x)))) continue;
                const auto base = uint8_t(teclado.getKeyValue(p).value_first);
                const auto c = teclado.getKey(p);
                if (base == KEY_ENTER) return Confirmar;
                if (base == KEY_BACKSPACE) entrada.apagar();
                else if (c == '`') return Cancelar;
                else if (teclado.keysState().fn) {
                    if (base == ',') entrada.esquerda();
                    else if (base == '/') entrada.direita();
                    else if (base == ';') entrada.inicio();
                    else if (base == '.') entrada.fim();
                    else continue;
                } else if (base == KEY_TAB || c < 32 || c > 126) continue;
                else if (!entrada.inserir(char(c))) return Limite;
                mudou = true;
            }
            return mudou ? Alterado : Nenhum;
        }

        void desenhar(int y) const {
            auto& lcd = M5Cardputer.Display;
            lcd.drawRoundRect(8, y, 224, 29, 3, Tema::destaque);
            lcd.setFont(&fonts::efontJA_12);
            lcd.setTextSize(1.5f);
            lcd.setTextColor(Tema::texto);
            char prefixo[N + 1];
            memcpy(prefixo, entrada.texto(), entrada.cursor());
            prefixo[entrada.cursor()] = 0;
            const int largura = lcd.textWidth(prefixo);
            const int x = largura > 196 ? 211 - largura : 15;
            lcd.setClipRect(14, y + 2, 212, 25);
            lcd.drawString(entrada.texto(), x, y + 5);
            lcd.fillRect(x + largura, y + 4, 2, 21, Tema::titulo);
            lcd.clearClipRect();
        }
    };
}
