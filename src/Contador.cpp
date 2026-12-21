#include "Contador.h"
#include "Tema.h"
#include <M5Cardputer.h>

namespace {
    constexpr int margem = 10;
    constexpr int linhaContador = 88;
    constexpr int alturaContador = 20;
    unsigned long totalEventos = 0;

    void desenharTelaInicial() {
        auto& tela = M5Cardputer.Display;
        tela.fillScreen(Tema::fundo);

        tela.setTextColor(Tema::destaque, Tema::fundo);
        tela.setTextSize(2);
        tela.drawString("CHORINHO", margem, 12);
        tela.drawFastHLine(margem, 40, tela.width() - 2 * margem, Tema::destaque);

        tela.setTextColor(Tema::texto, Tema::fundo);
        tela.setTextSize(1);
        tela.drawString("Pressione uma tecla", margem, 65);
    }

    void desenharContador() {
        auto& tela = M5Cardputer.Display;
        const int largura = tela.width() - margem;
        tela.fillRect(margem, linhaContador, largura, alturaContador, Tema::fundo);
        tela.setTextColor(Tema::texto, Tema::fundo);
        tela.setTextSize(2);
        tela.setCursor(margem, linhaContador);
        tela.printf("Eventos: %lu", totalEventos);
    }
}

void Contador::iniciar() {
    totalEventos = 0;
    desenharTelaInicial();
    desenharContador();
}

void Contador::atualizar() {
    auto& teclado = M5Cardputer.Keyboard;
    if (!teclado.isChange() || !teclado.isPressed()) {
        return;
    }

    ++totalEventos;
    desenharContador();
    Serial.printf("Eventos: %lu\n", totalEventos);
}
