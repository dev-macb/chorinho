#pragma once
#include <core/bloqueio/Notificacoes.h>

namespace Bloqueio {
    // Começa uma sessão nova, com o cachorro em pé e a pilha vazia.
    void reiniciar();
    void notificar(const Sinais& sinais);
    // Desenha a cena inteira. Use depois de limpar a tela.
    void iniciar(uint32_t tempo);
    void atualizar(uint32_t tempo);
    uint8_t icones();
    Item cena();
    bool bateriaBaixa();
}
