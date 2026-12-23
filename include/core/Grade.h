#pragma once
#include "MenuPrincipal.h"

namespace Menu {
    // Duas colunas. Quando a última linha tem uma célula, ela ocupa as duas.
    inline unsigned moverGrade(unsigned foco, unsigned total, Acao acao) {
        switch (acao) {
            case Acao::Esquerda: return foco % 2 ? foco - 1 : foco;
            case Acao::Direita: return foco % 2 == 0 && foco + 1 < total ? foco + 1 : foco;
            case Acao::Cima: return foco >= 2 ? foco - 2 : foco;
            case Acao::Baixo:
                if (foco / 2 == (total - 1) / 2) return foco;
                return foco + 2 < total ? foco + 2 : total - 1;
            default: return foco;
        }
    }
}
