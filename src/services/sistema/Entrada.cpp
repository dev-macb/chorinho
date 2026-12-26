#include "Entrada.h"
#include <M5Cardputer.h>

namespace Entrada {
    static_assert(Enter == KEY_ENTER && Backspace == KEY_BACKSPACE && Tab == KEY_TAB,
                  "Códigos do teclado Cardputer");

    static uint64_t mascara(unsigned coluna, unsigned linha) {
        if (coluna >= colunas || linha >= linhas) return 0;
        return uint64_t(1) << (linha * colunas + coluna);
    }

    unsigned quantidade() {
        return M5Cardputer.Keyboard.isPressed();
    }

    bool pressionada(char caractere) {
        return M5Cardputer.Keyboard.isKeyPressed(caractere);
    }

    Estado estado() {
        const auto& teclas = M5Cardputer.Keyboard.keysState();
        return {teclas.enter, teclas.del, teclas.fn, teclas.modifiers,
                teclas.hid_keys.data(), teclas.hid_keys.size()};
    }

    uint64_t mapa() {
        uint64_t pressionadas = 0;
        for (const auto& posicao : M5Cardputer.Keyboard.keyList())
            pressionadas |= mascara(posicao.x, posicao.y);
        return pressionadas;
    }

    Tecla tecla(unsigned indice) {
        auto& teclado = M5Cardputer.Keyboard;
        const auto posicao = teclado.keyList()[indice];
        return {mascara(posicao.x, posicao.y), uint8_t(teclado.getKeyValue(posicao).value_first),
                teclado.getKey(posicao)};
    }
}
