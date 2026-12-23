#pragma once

namespace Reprodutor {
    void iniciar();
    void parar();
    void pausar();
    void alternar();
    bool tocando();
    bool atualizar();
    const char* estado();
    const char* erro();
    unsigned segundos();
    unsigned duracao();
    unsigned progresso();
}
