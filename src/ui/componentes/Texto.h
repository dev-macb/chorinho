#pragma once
#include "ui/Tema.h"
#include "ui/Layout.h"
#include <M5Cardputer.h>

namespace Menu {
    inline void fonte(float escala = Layout::Fonte::normal, bool regular = false) {
        auto& tela = M5Cardputer.Display;
        tela.setFont(regular ? &fonts::efontJA_12 : &fonts::efontJA_12_b);
        tela.setTextSize(escala);
    }

    inline void limparFaixa(int y, int altura) {
        auto& tela = M5Cardputer.Display;
        tela.fillRect(0, y, tela.width(), altura, Tema::fundo);
    }

    inline void limparCabecalho() {
        auto& tela = M5Cardputer.Display;
        tela.fillRect(0, 0, tela.width(), alturaCabecalho, Tema::fundo);
    }

    inline void limparConteudo() {
        auto& tela = M5Cardputer.Display;
        tela.fillRect(0, inicioConteudo, tela.width(), tela.height() - inicioConteudo, Tema::fundo);
    }

    inline void escrever(const char* nome, int centro, int y, int largura, uint16_t cor,
                  float tamanho = Layout::Fonte::normal) {
        auto& tela = M5Cardputer.Display;
        fonte();
        const int natural = tela.textWidth(nome);
        const float escalaX = natural * tamanho > largura ? float(largura) / natural : tamanho;
        tela.setTextSize(escalaX, tamanho);
        tela.setTextColor(cor);
        tela.drawString(nome, centro - tela.textWidth(nome) / 2, y);
    }

    // Mede com a fonte ativa.
    inline bool cabeNaLinha(const char* texto) { return M5Cardputer.Display.textWidth(texto) <= Layout::util; }

    inline void centralizar(const char* texto, int y, uint16_t cor,
                            float tamanho = Layout::Fonte::normal) {
        escrever(texto, Layout::centro, y, Layout::util, cor, tamanho);
    }

    inline void cabecalho(const char* titulo, int x = Layout::margem) {
        auto& tela = M5Cardputer.Display;
        limparCabecalho();
        fonte(Layout::Fonte::titulo);
        tela.setTextColor(Tema::titulo);
        tela.drawString(titulo, x, 2);
    }

    inline int inicioRodape() {
        auto& tela = M5Cardputer.Display;
        fonte();
        return tela.height() - tela.fontHeight();
    }

    inline void limparRodape() {
        const int y = inicioRodape();
        limparFaixa(y, M5Cardputer.Display.height() - y);
    }

    inline void dica(const char* mensagem) {
        auto& tela = M5Cardputer.Display;
        escrever(mensagem, tela.width() / 2, inicioRodape(),
                 tela.width() - 2 * Layout::espaco, Tema::dica);
    }
}
