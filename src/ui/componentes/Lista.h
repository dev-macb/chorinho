#pragma once

#include "Icones.h"
#include "Texto.h"
#include <cstring>

namespace Menu {
    constexpr unsigned linhasVisiveis = 4;

    inline unsigned inicioLista(unsigned atual) {
        return atual < linhasVisiveis ? 0 : atual + 1 - linhasVisiveis;
    }

    inline void rolagemLista(unsigned inicio, unsigned total) {
        if (total <= linhasVisiveis) return;
        auto& lcd = M5Cardputer.Display;
        lcd.drawFastVLine(231, 23, 94, Tema::secundario);
        lcd.fillRect(230, 23 + inicio * 94 / total, 3, linhasVisiveis * 94 / total, Tema::destaque);
    }

    // Mede com a fonte ativa e corta somente entre caracteres UTF-8.
    inline void nomeLimitado(const char* nome, int x, int y, int largura) {
        auto& tela = M5Cardputer.Display;
        if (tela.textWidth(nome) <= largura) {
            tela.drawString(nome, x, y);
            return;
        }
        char rotulo[128];
        size_t n = strlen(nome);
        if (n > sizeof(rotulo) - 4) n = sizeof(rotulo) - 4;
        memcpy(rotulo, nome, n);
        while (n && (nome[n] & 0xc0) == 0x80) --n;
        while (n) {
            strcpy(rotulo + n, "...");
            if (tela.textWidth(rotulo) <= largura) break;
            do { --n; } while (n && (nome[n] & 0xc0) == 0x80);
        }
        tela.drawString(n ? rotulo : "...", x, y);
    }

    inline void desenharIcone(Icones::Simbolo simbolo, int esquerda, int topo, uint16_t cor) {
        auto& tela = M5Cardputer.Display;
        const auto& icone = Icones::simbolos[simbolo];
        for (int l = 0; l < 8; ++l) {
            for (int x = 0; x < 8; ++x) {
                if (icone[l] & (0x80 >> x))
                    tela.fillRect(esquerda + 2 * x, topo + 2 * l, 2, 2, cor);
            }
        }
    }

    void pararRolagemLista();
    void atualizarRolagemLista();
    void iniciarRolagemLista(const char* nome, int y, int largura, int excesso, bool documento);

    inline void linhaLista(unsigned linha, bool foco, Icones::Simbolo simbolo,
                           const char* nome, const char* status = nullptr, bool ativo = false) {
        auto& tela = M5Cardputer.Display;
        const int y = 23 + 24 * linha;
        if (foco) tela.drawRoundRect(8, y, 218, 22, 3, Tema::destaque);
        const auto corIcone = foco ? Tema::titulo : Tema::secundario;
        desenharIcone(simbolo, 15, y + 3, corIcone);
        const auto corTexto = foco ? Tema::destaque : Tema::secundario;
        tela.setFont(simbolo == Icones::Documento ? &fonts::efontJA_12 : &fonts::efontJA_12_b);
        int direita = 218;
        if (status) {
            tela.setTextSize(1);
            tela.setTextColor(ativo ? Tema::ativo : corTexto);
            direita -= tela.textWidth(status);
            tela.drawString(status, direita, y + 5);
            direita -= 6;
        }
        tela.setTextSize(1.5f);
        tela.setTextColor(corTexto);
        const int largura = direita - 39;
        if (foco) {
            pararRolagemLista();
            const int excesso = tela.textWidth(nome) - largura;
            if (excesso > 0 && largura > 0) {
                iniciarRolagemLista(nome, y + 2, largura, excesso, simbolo == Icones::Documento);
                return;
            }
        }
        nomeLimitado(nome, 39, y + 2, largura);
    }
}
