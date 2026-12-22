#pragma once
#include "MenuPrincipal.h"

namespace Menu {
    class Sistema {
    public:
        enum class Pedido { Nenhum, Reiniciar, Restaurar, Exportar, Importar };
        enum class Fase { Fechado, Lista, DataHora, Confirmacao, Ocupado, Sucesso, Erro };
        static constexpr size_t linhaDataHora = 2;
        static constexpr size_t linhaDefinicoes = 3;
        static constexpr size_t quantidade = linhaDefinicoes + 1;
        const char* mensagem() const { return aviso; }
        void concluir(bool ok, const char* texto) {
            etapa = ok ? Fase::Sucesso : Fase::Erro;
            aviso = texto;
        }
        Fase fase() const { return etapa; }
        size_t linha() const { return navegacao.selecionado(); }
        bool emDefinicoes() const { return !navegacao.naRaiz(); }
        Pedido pedido() const {
            constexpr Pedido acoes[] = {Pedido::Nenhum, Pedido::Restaurar, Pedido::Exportar, Pedido::Importar};
            static_assert(sizeof acoes / sizeof *acoes == quantidade, "Ações de definições");
            if (emDefinicoes()) return acoes[linha()];
            return linha() == 1 ? Pedido::Reiniciar : Pedido::Nenhum;
        }
        bool confirma() const { return sim; }
        void abrir() { navegacao = {}; etapa = Fase::Lista; }
        void falha() { concluir(false, "Falha ao restaurar"); }

        Pedido aplicar(Acao acao) {
            if (etapa == Fase::Lista) {
                if (acao == Acao::Cima) navegacao.selecionar((linha() + quantidade - 1) % quantidade);
                if (acao == Acao::Baixo) navegacao.selecionar((linha() + 1) % quantidade);
                if (acao == Acao::Voltar || (acao == Acao::Confirmar && !linha())) {
                    if (!navegacao.voltar()) etapa = Fase::Fechado;
                } else if (acao == Acao::Confirmar) {
                    sim = false;
                    if (!emDefinicoes() && linha() == linhaDefinicoes) navegacao.entrar();
                    else if (!emDefinicoes() && linha() == linhaDataHora) etapa = Fase::DataHora;
                    else if (pedido() != Pedido::Nenhum) etapa = Fase::Confirmacao;
                }
            } else if (etapa == Fase::Confirmacao) {
                if (acao == Acao::Esquerda) sim = false;
                if (acao == Acao::Direita) sim = true;
                if (acao == Acao::Voltar || acao == Acao::Confirmar) {
                    etapa = Fase::Lista;
                    if (acao == Acao::Confirmar && sim) {
                        const auto acaoConfirmada = pedido();
                        if (acaoConfirmada == Pedido::Exportar || acaoConfirmada == Pedido::Importar)
                            etapa = Fase::Ocupado;
                        return acaoConfirmada;
                    }
                }
            } else if ((etapa == Fase::DataHora || etapa == Fase::Erro || etapa == Fase::Sucesso) && (acao == Acao::Confirmar || acao == Acao::Voltar)) {
                etapa = Fase::Lista;
            }
            return Pedido::Nenhum;
        }

    private:
        const char* aviso = "";
        Fase etapa = Fase::Fechado;
        Navegacao<2> navegacao;
        bool sim = false;
    };
}
