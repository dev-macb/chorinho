#pragma once
#include <string>

struct lua_State;

namespace Apps {
    constexpr size_t limiteSalvos = 4096;

    struct DadosSalvos {
        std::string json;
        bool pendente = false;
    };

    int lerSalvos(lua_State* L, const DadosSalvos& dados);
    int gravarSalvos(lua_State* L, DadosSalvos& dados);
}
