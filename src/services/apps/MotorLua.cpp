#include "MotorLua.h"
#include <lua.hpp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

// Um erro da Lua salta por cima dos destrutores do C++. As funções chamadas
// por ela não podem manter objetos com destrutor.
namespace Apps {
    static constexpr int instrucoesPorConsulta = 1000;

    struct MotorLua::Abertura {
        const char* codigo;
        size_t tamanho;
        const char* nome;
        uint32_t semente;
        Registrar registrar;
    };

    struct MotorLua::Chamada {
        const char* funcao;
        const char* textos[2];
        const float* dt;
        bool resultado;
        bool obrigatoria;
    };

    static MotorLua& dono(lua_State* L) {
        void* contexto = nullptr;
        lua_getallocf(L, &contexto);
        return *static_cast<MotorLua*>(contexto);
    }

    void* MotorLua::alocar(void* contexto, void* bloco, size_t antes, size_t depois) {
        auto& motor = *static_cast<MotorLua*>(contexto);
        // Sem bloco, "antes" traz o tipo do objeto, e não um tamanho.
        if (!bloco) antes = 0;
        if (!depois) {
            free(bloco);
            motor.usada -= antes;
            return nullptr;
        }
        if (depois > antes && depois - antes > motor.limites.memoria - motor.usada) return nullptr;
        void* novo = realloc(bloco, depois);
        // A Lua exige que diminuir um bloco nunca falhe.
        if (!novo) return depois <= antes ? bloco : nullptr;
        motor.usada = motor.usada - antes + depois;
        if (motor.usada > motor.maxima) motor.maxima = motor.usada;
        return novo;
    }

    void MotorLua::vigiar(lua_State* L, lua_Debug*) {
        auto& motor = dono(L);
        if (!motor.estourou && motor.agora() - motor.inicio <= motor.prazo) return;
        motor.estourou = true;
        // Repete a cada instrução, para que um pcall do app não esconda o erro.
        lua_sethook(L, vigiar, LUA_MASKCOUNT, 1);
        luaL_error(L, "tempo esgotado");
    }

    static int definirMetatabela(lua_State* L) {
        const int tipo = lua_type(L, 2);
        luaL_checktype(L, 1, LUA_TTABLE);
        luaL_argexpected(L, tipo == LUA_TNIL || tipo == LUA_TTABLE, 2, "nil or table");
        if (luaL_getmetafield(L, 1, "__metatable") != LUA_TNIL)
            return luaL_error(L, "cannot change a protected metatable");
        if (tipo == LUA_TTABLE) {
            // A vigilância do tempo não age dentro de finalizadores.
            lua_pushliteral(L, "__gc");
            if (lua_rawget(L, 2) != LUA_TNIL) return luaL_error(L, "__gc não é permitido");
            lua_pop(L, 1);
        }
        lua_settop(L, 2);
        lua_setmetatable(L, 1);
        return 1;
    }

    static int limitarMovimento(lua_State* L) {
        const int64_t inicio = luaL_checkinteger(L, 2), fim = luaL_checkinteger(L, 3);
        luaL_argcheck(L, fim - inicio < 4096, 3, "table.move aceita até 4096 elementos");
        const int n = lua_gettop(L);
        lua_pushvalue(L, lua_upvalueindex(1));
        lua_insert(L, 1);
        lua_call(L, n, 1);
        return 1;
    }

    static int limitarRepeticao(lua_State* L) {
        luaL_argcheck(L, luaL_checkinteger(L, 2) <= 32768, 2, "string.rep aceita até 32768 repetições");
        const int n = lua_gettop(L);
        lua_pushvalue(L, lua_upvalueindex(1));
        lua_insert(L, 1);
        lua_call(L, n, 1);
        return 1;
    }

    static void limitar(lua_State* L, const char* biblioteca, const char* funcao, lua_CFunction limite) {
        lua_getglobal(L, biblioteca);
        lua_getfield(L, -1, funcao);
        lua_pushcclosure(L, limite, 1);
        lua_setfield(L, -2, funcao);
        lua_pop(L, 1);
    }

    int MotorLua::preparar(lua_State* L) {
        const auto& dados = *static_cast<const Abertura*>(lua_touserdata(L, 1));
        const luaL_Reg bibliotecas[] = {
            {LUA_GNAME, luaopen_base}, {LUA_TABLIBNAME, luaopen_table}, {LUA_STRLIBNAME, luaopen_string},
            {LUA_MATHLIBNAME, luaopen_math}, {LUA_UTF8LIBNAME, luaopen_utf8}
        };
        for (const auto& b : bibliotecas) {
            luaL_requiref(L, b.name, b.func, 1);
            lua_pop(L, 1);
        }
        for (const char* nome : {"load", "loadfile", "dofile", "collectgarbage", "print", "warn"}) {
            lua_pushnil(L);
            lua_setglobal(L, nome);
        }
        lua_pushcfunction(L, definirMetatabela);
        lua_setglobal(L, "setmetatable");
        limitar(L, LUA_TABLIBNAME, "move", limitarMovimento);
        limitar(L, LUA_STRLIBNAME, "rep", limitarRepeticao);

        lua_getglobal(L, LUA_STRLIBNAME);
        lua_pushnil(L);
        lua_setfield(L, -2, "dump");
        // Impede que o app troque os métodos usados por todos os textos.
        lua_pushliteral(L, "");
        lua_getmetatable(L, -1);
        lua_pushboolean(L, 0);
        lua_setfield(L, -2, "__metatable");
        lua_settop(L, 1);

        lua_getglobal(L, LUA_MATHLIBNAME);
        lua_getfield(L, -1, "randomseed");
        lua_pushinteger(L, static_cast<lua_Integer>(dados.semente));
        lua_call(L, 1, 0);
        lua_settop(L, 1);

        if (dados.registrar) dados.registrar(L);
        lua_settop(L, 1);
        // Somente texto: bytecode malformado pode corromper a memória.
        if (luaL_loadbufferx(L, dados.codigo, dados.tamanho, dados.nome, "t") != LUA_OK) return lua_error(L);
        lua_call(L, 0, 0);
        return 0;
    }

    int MotorLua::executar(lua_State* L) {
        auto& chamada = *static_cast<Chamada*>(lua_touserdata(L, 1));
        const int tipo = lua_getglobal(L, chamada.funcao);
        if (tipo == LUA_TNIL && !chamada.obrigatoria) return 0;
        if (tipo != LUA_TFUNCTION) return luaL_error(L, "%s deveria ser uma função", chamada.funcao);
        int argumentos = 0;
        for (const char* texto : chamada.textos) {
            if (!texto) continue;
            lua_pushstring(L, texto);
            ++argumentos;
        }
        if (chamada.dt) {
            lua_pushnumber(L, *chamada.dt);
            ++argumentos;
        }
        lua_call(L, argumentos, 1);
        chamada.resultado = lua_isboolean(L, -1) && lua_toboolean(L, -1);
        return 0;
    }

    bool MotorLua::proteger(int (*funcao)(lua_State*), void* dados, uint32_t limite) {
        if (!estado || *mensagem) return false;
        prazo = limite;
        inicio = agora();
        lua_sethook(estado, vigiar, LUA_MASKCOUNT, instrucoesPorConsulta);
        // Nenhuma das duas inclusões aloca memória, portanto não podem falhar.
        lua_pushcfunction(estado, funcao);
        lua_pushlightuserdata(estado, dados);
        const bool ok = lua_pcall(estado, 1, 0, 0) == LUA_OK;
        if (!ok) {
            const char* texto = lua_type(estado, -1) == LUA_TSTRING ? lua_tostring(estado, -1) : "erro sem mensagem";
            snprintf(mensagem, sizeof mensagem, "%s", *texto ? texto : "erro sem mensagem");
        } else if (agora() - inicio > prazo) {
            // Uma função C pode voltar sem atingir a próxima consulta do hook.
            estourou = true;
            snprintf(mensagem, sizeof mensagem, "tempo esgotado");
        }
        lua_settop(estado, 0);
        return ok && !estourou;
    }

    bool MotorLua::abrir(const char* codigo, size_t tamanho, const char* nome,
                         Relogio relogio, uint32_t semente, Registrar registrar, void* contexto) {
        fechar();
        *mensagem = 0;
        estourou = false;
        usada = maxima = 0;
        agora = relogio;
        inicioAbertura = agora();
        estado = lua_newstate(alocar, this);
        if (!estado) {
            snprintf(mensagem, sizeof mensagem, "not enough memory");
            return false;
        }
        *static_cast<void**>(lua_getextraspace(estado)) = contexto;
        Abertura dados{codigo, tamanho, nome, semente, registrar};
        return proteger(preparar, &dados, limites.aberturaMs);
    }

    void MotorLua::fechar() {
        if (!estado) return;
        lua_sethook(estado, nullptr, 0, 0);
        lua_close(estado);
        estado = nullptr;
    }

    bool MotorLua::chamar(Chamada& chamada) { return proteger(executar, &chamada, limites.chamadaMs); }

    bool MotorLua::iniciar() {
        if (!estado || *mensagem) return false;
        const uint32_t gasto = agora() - inicioAbertura;
        if (gasto >= limites.aberturaMs) {
            estourou = true;
            snprintf(mensagem, sizeof mensagem, "tempo esgotado na abertura");
            return false;
        }
        Chamada chamada{"iniciar", {nullptr, nullptr}, nullptr, false, false};
        return proteger(executar, &chamada, limites.aberturaMs - gasto);
    }

    bool MotorLua::chamar(const char* funcao, bool obrigatoria) {
        Chamada chamada{funcao, {nullptr, nullptr}, nullptr, false, obrigatoria};
        return chamar(chamada);
    }

    bool MotorLua::tecla(const char* nome, const char* caractere) {
        Chamada chamada{"tecla", {nome, caractere}, nullptr, false, false};
        return chamar(chamada);
    }

    bool MotorLua::atualizar(float dt, bool& desenhar) {
        Chamada chamada{"atualizar", {nullptr, nullptr}, &dt, false, false};
        const bool ok = chamar(chamada);
        desenhar = ok && chamada.resultado;
        return ok;
    }
}
