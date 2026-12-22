#include "Bloqueio.h"
#include "Cena.h"
#include "ui/Tema.h"
#include <M5Cardputer.h>

namespace Bloqueio {
    static Passeio::Cena cena, anterior;
    static uint32_t ultimo;

    void iniciar(uint32_t tempo) {
        memset(&anterior, 0, sizeof anterior);
        ultimo = (tempo + Passeio::periodo - 40) % Passeio::periodo;
        atualizar(tempo);
    }

    void atualizar(uint32_t tempo) {
        if ((tempo + Passeio::periodo - ultimo) % Passeio::periodo < 40) return;
        ultimo = tempo;
        cena.desenhar(tempo);
        auto& lcd = M5Cardputer.Display;
        // Envia somente as linhas alteradas, ampliadas 2x sem interpolação.
        static lgfx::rgb565_t faixa[2][240];
        lcd.startWrite();
        for (int y = 11; y < Passeio::Cena::altura; ++y) {
            if (!memcmp(cena.mapa[y], anterior.mapa[y], sizeof cena.mapa[y])) continue;
            for (int x = 0; x < Passeio::Cena::largura; ++x) {
                const auto cor = cena.aceso(x,y) ? Tema::destaque : Tema::fundo;
                faixa[0][2*x] = faixa[0][2*x+1] = lgfx::rgb565_t(cor);
            }
            memcpy(faixa[1], faixa[0], sizeof faixa[0]);
            lcd.pushImage(0, y*2, 240, 2, &faixa[0][0]);
        }
        lcd.endWrite();
        anterior = cena;
    }
}
