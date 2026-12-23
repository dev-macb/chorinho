#pragma once
#include <core/interface/MenuPrincipal.h>

namespace Menu {
    namespace Configuracoes {
        bool aberta();
        bool abrir(const Estado& estado);
        bool tratar(const Estado& estado, Acao acao);
        // Retorna true quando é necessário recompor a tela inteira.
        bool atualizarSelecao(const Estado& estado, unsigned antes);
        void desenhar(const Estado& estado);
        bool ocupada();
        bool concluirTransferencia();
        bool exibindoBateria();
        void atualizarBateria();
    }
}
