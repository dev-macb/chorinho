#pragma once
#include "services/apps/ApiLua.h"

namespace QuadroApp {
    bool criar();
    void liberar();
    void apresentar();
    void desenhar(const Apps::ApiLua::Desenho& comando);
    int larguraTexto(const char* texto, int tamanho);
}
