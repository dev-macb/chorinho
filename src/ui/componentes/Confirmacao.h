#pragma once
#include "Texto.h"

namespace Menu {
    inline void confirmar(const char* pergunta, const char* detalhe, const char* acao,
                          bool sim, bool destrutivo = false) {
        auto& tela = M5Cardputer.Display;
        const auto cor = destrutivo ? Tema::perigo : Tema::destaque;
        escrever(pergunta, 120, 28, 224, destrutivo ? Tema::perigo : Tema::texto, 1.5f);
        escrever(detalhe, 120, 52, 224, Tema::texto);
        tela.drawRoundRect(sim ? 124 : 8, 75, 108, 27, 4, sim ? cor : Tema::destaque);
        escrever("Cancelar", 62, 81, 100, sim ? Tema::secundario : Tema::destaque, 1.25f);
        escrever(acao, 178, 81, 100, sim || destrutivo ? cor : Tema::secundario, 1.25f);
        dica("< > escolher  Enter: OK  Esc: voltar");
    }
}
