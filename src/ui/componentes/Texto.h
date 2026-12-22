#pragma once
#include "ui/Tema.h"
#include <M5Cardputer.h>

namespace Menu {
    inline void escrever(const char* nome, int centro, int y, int largura, uint16_t cor,
                  float tamanho = 1.0f) {
        auto& tela = M5Cardputer.Display;
        tela.setFont(&fonts::efontJA_12_b);
        tela.setTextSize(1);
        const int natural = tela.textWidth(nome);
        const float escalaX = natural * tamanho > largura ? float(largura) / natural : tamanho;
        tela.setTextSize(escalaX, tamanho);
        tela.setTextColor(cor);
        tela.drawString(nome, centro - tela.textWidth(nome) / 2, y);
    }

    inline void cabecalho(const char* titulo) {
        auto& tela = M5Cardputer.Display;
        tela.fillRect(0, 0, tela.width(), 20, Tema::fundo);
        tela.setFont(&fonts::efontJA_12_b);
        tela.setTextSize(1.25f);
        tela.setTextColor(Tema::titulo);
        tela.drawString(titulo, 8, 2);
    }

    inline int inicioRodape() {
        auto& tela = M5Cardputer.Display;
        tela.setFont(&fonts::efontJA_12_b);
        tela.setTextSize(1);
        return tela.height() - tela.fontHeight();
    }

    inline void dica(const char* mensagem) {
        auto& tela = M5Cardputer.Display;
        escrever(mensagem, tela.width() / 2, inicioRodape(),
                 tela.width() - 12, Tema::dica);
    }
}
