#pragma once
#include <core/interface/Acao.h>

// Teste de viabilidade da Lua. Existe somente no ambiente cardputer_lua.
namespace TesteLua {
    bool aberto();
    void abrir();
    bool tratar(Menu::Acao acao);
    bool atualizar(bool visivel);
    void desenhar();
}
