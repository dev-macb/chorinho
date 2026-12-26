#pragma once
#include <stdint.h>

namespace Microfone {
    enum class Estado { Fechado, Monitor, Gravando, Pausado, Salvo, Erro };
    enum class Atualizacao { Nenhuma, Espectro, Encerrada };

    bool disponivel();
    Estado estado();
    bool monitorando();
    const char* aviso();
    const char* caminhoSalvo();
    unsigned segundos();
    const uint8_t* espectro();

    void abrir();
    void gravar();
    void alternarPausa();
    void encerrar();
    void fechar();
    Atualizacao atualizar(bool analisarEspectro);
}
