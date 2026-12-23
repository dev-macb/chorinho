#include "ui/Desempenho.h"
#include "Bloqueio.h"
#include "Cena.h"
#include "ui/Tema.h"
#include <M5Cardputer.h>

namespace Bloqueio {
    static Motor motor;
    static Cena quadro, anterior;
    static uint32_t ultimo;

    static const uint16_t paleta[] = {Tema::fundo, Tema::destaque, Tema::titulo, Tema::secundario, Tema::paisagem};
    static_assert(sizeof paleta / sizeof *paleta == totalCores, "Falta cor na paleta");

    void reiniciar() { motor = Motor(esp_random()); }
    void notificar(const Sinais& sinais) { motor.notificar(sinais); }
    uint8_t icones() { return motor.icones(); }
    Item cena() { return motor.cena(); }
    bool bateriaBaixa() { return motor.bateriaBaixa(); }

    static void apresentar() {
        UI_PARCIAL();
        quadro.desenhar(motor);
        auto& lcd = M5Cardputer.Display;
        static lgfx::rgb565_t faixa[4 * Cena::largura];
        lcd.startWrite();
        for (int y = Cena::topo; y < Cena::altura; ++y) {
            const auto trecho = quadro.alteracao(y, anterior);
            const int largura = 2 * (trecho.fim - trecho.inicio);
            if (!largura) continue;
            for (int x = trecho.inicio; x < trecho.fim; ++x) {
                const int i = 2 * (x - trecho.inicio);
                faixa[i] = faixa[i+1] = lgfx::rgb565_t(paleta[quadro.em(x, y)]);
            }
            // pushImage espera as duas linhas ampliadas contíguas.
            memcpy(faixa + largura, faixa, largura * sizeof faixa[0]);
            lcd.pushImage(2 * trecho.inicio, y*2, largura, 2, faixa);
        }
        lcd.endWrite();
        anterior = quadro;
    }

    void iniciar(uint32_t tempo) {
        memset(&anterior, 0, sizeof anterior);
        ultimo = tempo;
        motor.passo();
        apresentar();
    }

    void atualizar(uint32_t tempo) {
        uint32_t passos = (tempo - ultimo) / passoMs;
        if (!passos) return;
        ultimo += passos * passoMs;
        // Depois de um atraso longo, retoma sem tentar recuperar todo o tempo.
        for (passos = passos < 5 ? passos : 5; passos; --passos) motor.passo();
        apresentar();
    }
}
