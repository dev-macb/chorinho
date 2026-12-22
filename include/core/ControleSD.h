#pragma once
#include "MenuPrincipal.h"
#include <stdint.h>

namespace Cartao {

    inline int deslocamento(uint32_t tempo, int excesso, uint32_t passo = 35) {
        if (excesso <= 0) return 0;
        constexpr uint32_t pausa = 1200;
        const uint32_t fase = tempo % (2 * pausa + excesso * passo);
        if (fase <= pausa) return 0;
        const int x = (fase - pausa) / passo;
        return x > excesso ? excesso : x;
    }

    struct Confirmacao {
        bool selecionado = false;
        enum class Resultado { Aguardar, Cancelar, Confirmar };
        Resultado aplicar(Menu::Acao acao) {
            using Menu::Acao;
            if (acao == Acao::Voltar) return Resultado::Cancelar;
            if (acao == Acao::Esquerda) selecionado = false;
            if (acao == Acao::Direita) selecionado = true;
            if (acao == Acao::Confirmar)
                return selecionado ? Resultado::Confirmar : Resultado::Cancelar;
            return Resultado::Aguardar;
        }
    };
}
