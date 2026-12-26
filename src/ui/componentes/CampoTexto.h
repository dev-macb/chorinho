#pragma once
#include "Texto.h"
#include <core/interface/EntradaTexto.h>

namespace Menu {
    inline uint64_t teclasFisicasPressionadas() {
        uint64_t mapa = 0;
        for (auto p : M5Cardputer.Keyboard.keyList())
            mapa |= uint64_t(1) << (p.y * 14 + p.x);
        return mapa;
    }

    template<size_t N>
    class CampoTexto {
        uint64_t anteriores = 0;
    public:
        enum Resultado { Nenhum, Alterado, Confirmar, Cancelar, Limite };
        EntradaTexto<N> entrada;
        void abrir(const char* inicial) {
            entrada.iniciar(inicial);
            anteriores = teclasFisicasPressionadas();
        }
        Resultado ler() {
            auto& teclado = M5Cardputer.Keyboard;
            const auto mapa = teclasFisicasPressionadas();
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
            lcd.drawRoundRect(Layout::margem, y, Layout::util, Layout::Campo::altura, Layout::raio, Tema::destaque);
            fonte(Layout::Fonte::destaque, true);
            lcd.setTextColor(Tema::texto);
            char prefixo[N + 1];
            memcpy(prefixo, entrada.texto(), entrada.cursor());
            prefixo[entrada.cursor()] = 0;
            const int largura = lcd.textWidth(prefixo);
            constexpr int inicio = Layout::margem + Layout::espaco + 1;
            constexpr int limite = Layout::largura - inicio - 14;
            const int x = largura > limite - inicio ? limite - largura : inicio;
            lcd.setClipRect(inicio - 1, y + 2, Layout::util - 2 * Layout::espaco, Layout::Campo::altura - 4);
            lcd.drawString(entrada.texto(), x, y + 5);
            lcd.fillRect(x + largura, y + 4, 2, 21, Tema::titulo);
            lcd.clearClipRect();
        }
    };
}
