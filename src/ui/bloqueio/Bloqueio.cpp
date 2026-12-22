#include "ui/Desempenho.h"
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
        UI_PARCIAL();
        cena.desenhar(tempo);
        auto& lcd = M5Cardputer.Display;
        static lgfx::rgb565_t faixa[4 * Passeio::Cena::largura];
        lcd.startWrite();
        for (int y = 11; y < Passeio::Cena::altura; ++y) {
            const auto trecho = cena.alteracao(y, anterior);
            const int largura = 2 * (trecho.fim - trecho.inicio);
            if (!largura) continue;
            for (int x = trecho.inicio; x < trecho.fim; ++x) {
                const auto cor = cena.aceso(x,y) ? Tema::destaque : Tema::fundo;
                const int i = 2 * (x - trecho.inicio);
                faixa[i] = faixa[i+1] = lgfx::rgb565_t(cor);
            }
            // pushImage espera as duas linhas ampliadas contíguas.
            memcpy(faixa + largura, faixa, largura * sizeof faixa[0]);
            lcd.pushImage(2 * trecho.inicio, y*2, largura, 2, faixa);
        }
        lcd.endWrite();
        anterior = cena;
    }
}
