#pragma once
#include <core/interface/Acao.h>
#include <stdint.h>

namespace Cartao {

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
