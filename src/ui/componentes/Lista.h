#pragma once

#include "ui/Desempenho.h"
#include "DesenhoIcone.h"
#include "Texto.h"
#include <cstring>

namespace Menu {
    inline void rolagemLista(unsigned inicio, unsigned total) {
        if (total <= linhasVisiveis) return;
        auto& lcd = M5Cardputer.Display;
        using namespace Layout::Lista;
        lcd.drawFastVLine(trilho + 1, topo, comprimento, Tema::secundario);
        lcd.fillRect(trilho, topo + inicio * comprimento / total, 3,
                     linhasVisiveis * comprimento / total, Tema::destaque);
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

    void pararRolagemLista();
    void atualizarRolagemLista();
    void iniciarRolagemLista(const char* nome, int y, int largura, int excesso, bool documento);

    // O chamador garante que a página não mudou. O rodapé acompanha a seleção.
    template<class Desenhar>
    void atualizarLinhas(Linhas linhas, Desenhar desenhar) {
        UI_PARCIAL();
        auto& tela = M5Cardputer.Display;
        pararRolagemLista();
        tela.startWrite();
        for (unsigned i = 0; i < linhasVisiveis; ++i) {
            if (linhas.inclui(i))
                tela.fillRect(Layout::margem, Layout::Lista::y(i), Layout::Lista::largura,
                              Layout::Lista::altura, Tema::fundo);
        }
        limparRodape();
        desenhar(linhas);
        tela.endWrite();
    }

    inline void linhaLista(unsigned linha, bool foco, Icones::Simbolo simbolo,
                           const char* nome, const char* status = nullptr, bool ativo = false) {
        auto& tela = M5Cardputer.Display;
        const int y = Layout::Lista::y(linha);
        if (foco) tela.drawRoundRect(Layout::margem, y, Layout::Lista::largura, Layout::Lista::altura, Layout::raio, Tema::destaque);
        const auto corIcone = foco ? Tema::titulo : Tema::secundario;
        desenharIcone(simbolo, Layout::Lista::icone, y + 3, corIcone);
        const auto corTexto = foco ? Tema::destaque : Tema::secundario;
        fonte(status ? Layout::Fonte::normal : Layout::Fonte::destaque, simbolo == Icones::Documento);
        int direita = Layout::Lista::direita;
        if (status) {
            tela.setTextColor(ativo ? Tema::ativo : corTexto);
            direita -= tela.textWidth(status);
            tela.drawString(status, direita, y + 5);
            direita -= Layout::espaco;
            tela.setTextSize(Layout::Fonte::destaque);
        }
        tela.setTextColor(corTexto);
        const int largura = direita - Layout::Lista::texto;
        if (foco) pararRolagemLista();
        if (largura <= 0) return;
        if (!foco) {
            nomeLimitado(nome, Layout::Lista::texto, y + 2, largura);
            return;
        }
        const int excesso = tela.textWidth(nome) - largura;
        if (excesso > 0)
            iniciarRolagemLista(nome, y + 2, largura, excesso, simbolo == Icones::Documento);
        else
            tela.drawString(nome, Layout::Lista::texto, y + 2);
    }
}
