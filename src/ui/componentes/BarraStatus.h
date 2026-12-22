#pragma once

namespace Menu {
    struct Status {
        int minutoDoDia; // -1 quando o relogio ainda nao foi ajustado
        int nivel;       // -1 para bateria indisponivel
        bool carregando;
        bool relogioAtivo;
    };

    // Forcar ao retornar de outra tela ou depois de limpar o cabecalho.
    void desenharStatus(Status atual, bool forcar);
}
