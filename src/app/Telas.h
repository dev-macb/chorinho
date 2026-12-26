#pragma once
#include <core/interface/MenuPrincipal.h>

namespace Telas {
    enum class Entrada { Acoes, Direta, DiretaComRolagem, Ocupada };
    enum class Interrupcao { Bloqueio, Aviso, TelaApagada };

    struct Tela {
        bool (*abrir)(const Menu::Estado&);
        bool (*aberta)();
        bool (*tratar)(const Menu::Estado&, Menu::Acao);
        bool (*atualizar)(bool visivel);
        void (*desenhar)(const Menu::Estado&);
        Entrada (*entrada)();
        void (*interromper)(Interrupcao);
        void (*retomar)();
        bool restaurarAoSair;
        bool (*tratarEntradaDireta)();
    };

    // Atualizar e tratar retornam true quando é preciso redesenhar o conteúdo.
    bool abrir(const Menu::Estado& menu);
    const Tela* ativa();
    void atualizarSegundoPlano();
    void atualizarBloqueio();
    void interromper(Interrupcao motivo);
    void retomar();
}
