#pragma once
#include "DesenhoIcone.h"
#include "Texto.h"

namespace Menu {
    struct BotaoGrade {
        const char* rotulo;
        Icones::Simbolo icone;
    };

    inline void botaoGrade(unsigned item, unsigned total, BotaoGrade botao, bool foco, bool habilitado) {
        using namespace Layout::Grade;
        auto& tela = M5Cardputer.Display;
        const bool ocupaLinha = total % 2 && item == total - 1;
        const int esquerda = x(item);
        const int topo = y(item);
        const int medida = ocupaLinha ? 2 * largura + 4 : largura;
        auto cor = habilitado ? Tema::texto : Tema::desabilitado;
        tela.fillRect(esquerda, topo, medida, altura, Tema::fundo);
        tela.drawRoundRect(esquerda, topo, medida, altura, Layout::raio,
                           foco ? Tema::destaque : Tema::secundario);
        if (botao.icone != Icones::TotalSimbolos) {
            constexpr int icone = 24;
            desenharMapa(Icones::simbolos[botao.icone], esquerda + Layout::espaco, topo + (altura - icone) / 2, 3, cor);
            escrever(botao.rotulo, esquerda + (medida + icone) / 2 + 2, topo + 7,
                     medida - icone - 2 * Layout::espaco, cor, Layout::Fonte::titulo);
        } else {
            escrever(botao.rotulo, esquerda + medida / 2, topo + 6, medida - 2 * Layout::espaco,
                     cor, Layout::Fonte::destaque);
        }
    }
}
