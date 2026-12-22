#pragma once
#include "MenuPrincipal.h"

namespace Menu {
    class Sistema {
    public:
        enum class Pedido { Nenhum, Reiniciar, Restaurar };
        enum class Fase { Fechado, Lista, Confirmacao, Erro };
        Fase fase() const { return etapa; }
        size_t linha() const { return indice; }
        bool confirma() const { return sim; }
        void abrir() { indice = 0; etapa = Fase::Lista; }
        void falha() { etapa = Fase::Erro; }

        Pedido aplicar(Acao acao) {
            if (etapa == Fase::Lista) {
                if (acao == Acao::Cima) indice = (indice + 2) % 3;
                if (acao == Acao::Baixo) indice = (indice + 1) % 3;
                if (acao == Acao::Voltar) etapa = Fase::Fechado;
                if (acao == Acao::Confirmar) {
                    sim = false;
                    etapa = indice ? Fase::Confirmacao : Fase::Fechado;
                }
            } else if (etapa == Fase::Confirmacao) {
                if (acao == Acao::Esquerda) sim = false;
                if (acao == Acao::Direita) sim = true;
                if (acao == Acao::Voltar || acao == Acao::Confirmar) {
                    etapa = Fase::Lista;
                    if (acao == Acao::Confirmar && sim)
                        return indice == 1 ? Pedido::Reiniciar : Pedido::Restaurar;
                }
            } else if (etapa == Fase::Erro && (acao == Acao::Confirmar || acao == Acao::Voltar)) {
                etapa = Fase::Lista;
            }
            return Pedido::Nenhum;
        }

    private:
        Fase etapa = Fase::Fechado;
        size_t indice = 0;
        bool sim = false;
    };
}
