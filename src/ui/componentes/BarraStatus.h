#pragma once
#include <stdint.h>

namespace Menu {
    struct Status {
        int minutoDoDia; // -1 quando o relogio ainda nao foi ajustado
        int nivel;       // -1 para bateria indisponivel
        bool alimentacaoDetectada;
        bool bateriaBaixa;
        uint8_t icones;  // Um bit por ícone, na ordem de Bloqueio::Item.
        int emCena;      // Ícone em laranja, -1 para nenhum
    };

    // Forcar ao retornar de outra tela ou depois de limpar o cabecalho.
    void desenharStatus(Status atual, bool forcar);
}
