#pragma once
#include "MenuPrincipal.h"

namespace Menu {
    class Sistema {
    public:
        enum class Pedido { Nenhum, Reiniciar, Restaurar, Exportar, Importar };
        enum class Fase { Fechado, Lista, Confirmacao, Ocupado, Sucesso, Erro };
        static constexpr size_t quantidade = 5;
        const char* mensagem() const { return aviso; }
        void concluir(bool ok, const char* texto) {
            etapa = ok ? Fase::Sucesso : Fase::Erro;
            aviso = texto;
        }
        Fase fase() const { return etapa; }
        size_t linha() const { return indice; }
        bool confirma() const { return sim; }
        void abrir() { indice = 0; etapa = Fase::Lista; }
        void falha() { concluir(false, "Falha ao restaurar"); }

        Pedido aplicar(Acao acao) {
            if (etapa == Fase::Lista) {
                if (acao == Acao::Cima) indice = (indice + quantidade - 1) % quantidade;
                if (acao == Acao::Baixo) indice = (indice + 1) % quantidade;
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
                    if (acao == Acao::Confirmar && sim) {
                        if (indice >= 3) etapa = Fase::Ocupado;
                        return static_cast<Pedido>(indice);
                    }
                }
            } else if ((etapa == Fase::Erro || etapa == Fase::Sucesso) && (acao == Acao::Confirmar || acao == Acao::Voltar)) {
                etapa = Fase::Lista;
            }
            return Pedido::Nenhum;
        }

    private:
        const char* aviso = "";
        Fase etapa = Fase::Fechado;
        size_t indice = 0;
        bool sim = false;
    };
}
