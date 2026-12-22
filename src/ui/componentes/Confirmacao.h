#pragma once
#include "Texto.h"

namespace Menu {
    inline void botoesConfirmacao(const char* acao, bool sim, bool destrutivo) {
        using namespace Layout::Confirmacao;
        auto& tela = M5Cardputer.Display;
        const auto cor = destrutivo ? Tema::perigo : Tema::destaque;
        tela.drawRoundRect(sim ? direita : esquerda, topo, largura, altura, 4,
                           sim ? cor : Tema::destaque);
        escrever("Cancelar", esquerda + largura / 2, topo + 6, largura - Layout::margem,
                 sim ? Tema::secundario : Tema::destaque, Layout::Fonte::titulo);
        escrever(acao, direita + largura / 2, topo + 6, largura - Layout::margem,
                 sim || destrutivo ? cor : Tema::secundario, Layout::Fonte::titulo);
    }

    inline void confirmar(const char* pergunta, const char* detalhe, const char* acao,
                          bool sim, bool destrutivo = false, bool parcial = false) {
        if (parcial) {
            limparFaixa(Layout::Confirmacao::topo, Layout::Confirmacao::altura);
        } else {
            centralizar(pergunta, 28, destrutivo ? Tema::perigo : Tema::texto, Layout::Fonte::destaque);
            centralizar(detalhe, 52, Tema::texto);
            dica("< > escolher  Enter: OK  Esc: voltar");
        }
        botoesConfirmacao(acao, sim, destrutivo);
    }
}
