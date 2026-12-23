#pragma once
#include "MenuPrincipal.h"

namespace Menu {
    struct EscolhaConfirmacao {
        bool selecionado = false;
        enum class Resultado { Aguardar, Cancelar, Confirmar };
        Resultado aplicar(Acao acao) {
            if (acao == Acao::Voltar) return Resultado::Cancelar;
            if (acao == Acao::Esquerda) selecionado = false;
            if (acao == Acao::Direita) selecionado = true;
            if (acao == Acao::Confirmar)
                return selecionado ? Resultado::Confirmar : Resultado::Cancelar;
            return Resultado::Aguardar;
        }
    };
}
