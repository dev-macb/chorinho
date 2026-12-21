#pragma once

#include "Navegacao.h"

namespace Menu {
    enum class Acao { Nenhuma, Esquerda, Direita, Confirmar, Voltar };
    constexpr const char* nomes[] = {
        "Apps", "Módulos", "Ferramentas", "Arquivo", "Configurações"
    };
    constexpr size_t quantidade = sizeof(nomes) / sizeof(nomes[0]);

    class Estado {
        Navegacao<2> navegacao;

    public:
        size_t categoria() const { return navegacao.selecaoRaiz(); }
        bool noSubmenu() const { return !navegacao.naRaiz(); }
        size_t anterior() const { return (categoria() + quantidade - 1) % quantidade; }
        size_t proxima() const { return (categoria() + 1) % quantidade; }

        bool aplicar(Acao acao) {
            if (acao == Acao::Voltar) return navegacao.voltar();
            if (acao == Acao::Confirmar) {
                // A única opção dos submenus é Voltar.
                return noSubmenu() ? navegacao.voltar() : navegacao.entrar();
            }
            if (noSubmenu() || acao == Acao::Nenhuma) return false;
            navegacao.selecionar(acao == Acao::Esquerda ? anterior() : proxima());
            return true;
        }
    };
}
