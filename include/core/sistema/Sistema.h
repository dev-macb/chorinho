#pragma once
#include <core/interface/Acao.h>
#include <core/interface/Navegacao.h>

namespace Menu {
    class Sistema {
    public:
        enum class Pedido { Nenhum, Reiniciar, Restaurar, Exportar, Importar, PrepararFormato };
        enum class Fase { Fechado, Lista, Bateria, DataHora, Confirmacao, Ocupado, Sucesso, Erro };
        static constexpr size_t itensArmazenamento = 5;
        size_t quantidade() const { return armazenamento ? itensArmazenamento : 3; }
        const char* mensagem() const { return aviso; }
        void concluir(bool ok, const char* texto) {
            etapa = ok ? Fase::Sucesso : Fase::Erro;
            aviso = texto;
        }
        Fase fase() const { return etapa; }
        size_t linha() const { return navegacao.selecionado(); }
        bool emArmazenamento() const { return armazenamento && etapa != Fase::Fechado; }
        Pedido pedido() const {
            constexpr Pedido acoes[] = {Pedido::Nenhum, Pedido::Importar, Pedido::Exportar, Pedido::Restaurar, Pedido::PrepararFormato};
            static_assert(sizeof acoes / sizeof *acoes == itensArmazenamento, "Ações de armazenamento");
            if (emArmazenamento()) return acoes[linha()];
            return linha() == 1 ? Pedido::Reiniciar : Pedido::Nenhum;
        }
        bool confirma() const { return sim; }
        void abrirEnergia() { *this = {}; etapa = Fase::Lista; navegacao.selecionar(primeiraOpcao); }
        void abrirArmazenamento() { abrirEnergia(); armazenamento = true; }
        void abrirDataHora() { *this = {}; etapa = Fase::DataHora; }
        void falha() { concluir(false, "Falha ao restaurar"); }

        Pedido aplicar(Acao acao) {
            if (etapa == Fase::Lista) {
                const auto total = quantidade();
                if (acao == Acao::Cima) navegacao.selecionar((linha() + total - 1) % total);
                if (acao == Acao::Baixo) navegacao.selecionar((linha() + 1) % total);
                if (acao == Acao::Voltar || (acao == Acao::Confirmar && !linha())) {
                    etapa = Fase::Fechado;
                } else if (acao == Acao::Confirmar) {
                    sim = false;
                    if (!armazenamento && linha() == 2) etapa = Fase::Bateria;
                    else if (pedido() == Pedido::PrepararFormato) return Pedido::PrepararFormato;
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
            } else if ((etapa == Fase::Bateria || etapa == Fase::Erro || etapa == Fase::Sucesso) && (acao == Acao::Confirmar || acao == Acao::Voltar)) {
                etapa = Fase::Lista;
            } else if (etapa == Fase::DataHora && (acao == Acao::Confirmar || acao == Acao::Voltar)) {
                etapa = Fase::Fechado;
            }
            return Pedido::Nenhum;
        }

    private:
        const char* aviso = "";
        Fase etapa = Fase::Fechado;
        Navegacao<1> navegacao;
        bool armazenamento = false;
        bool sim = false;
    };
}
