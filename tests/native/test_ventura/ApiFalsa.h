#pragma once
#include <services/apps/MotorLua.h>
#include <lua.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

// API 1 simulada: confere os argumentos e guarda o que o app desenhou, tocou e salvou.
// As funções chamadas pela Lua só usam objetos com destrutor depois da última chance de erro.
namespace ApiFalsa {
    struct Registro {
        std::vector<std::string> textos;
        unsigned desenhos, sons, gravacoes;
        uint32_t cores[16];
        unsigned totalCores;
        // Recebe cada chamada de desenho, com os argumentos ainda na pilha.
        void (*observador)(const char* nome, lua_State* L);
    };
    inline Registro& registro() {
        static Registro r{};
        return r;
    }

    inline const char* pasta() { return "exemplos/apps/ventura/"; }

    inline std::string lerArquivo(const std::string& nome) {
        std::string raiz = __FILE__;
        raiz.erase(raiz.find_last_of("/\\") + 1);
        std::string texto;
        for (const auto& base : {std::string(), raiz + "../../../"}) {
            FILE* f = fopen((base + pasta() + nome).c_str(), "rb");
            if (!f) continue;
            char bloco[1024];
            for (size_t n; (n = fread(bloco, 1, sizeof bloco, f)) > 0;) texto.append(bloco, n);
            fclose(f);
            break;
        }
        return texto;
    }

    inline uint32_t relogio() {
        using namespace std::chrono;
        return uint32_t(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    }

    inline void coordenada(lua_State* L, int i) {
        const lua_Number v = luaL_checknumber(L, i);
        if (!(std::fabs(v) < 1000)) luaL_error(L, "coordenada %d fora da faixa", i);
    }

    inline void corValida(lua_State* L, int i) {
        const lua_Integer c = luaL_checkinteger(L, i);
        if (c < 0 || c >= lua_Integer(registro().totalCores)) luaL_error(L, "cor inválida");
    }

    inline int anotar(lua_State* L, const char* nome) {
        ++registro().desenhos;
        if (registro().observador) registro().observador(nome, L);
        return 0;
    }

    inline int limpar(lua_State* L) {
        corValida(L, 1);
        registro().textos.clear();
        return anotar(L, "limpar");
    }
    template<int coordenadas>
    void forma(lua_State* L) {
        for (int i = 1; i <= coordenadas; ++i) coordenada(L, i);
        corValida(L, coordenadas + 1);
    }
    inline int linha(lua_State* L) { forma<4>(L); return anotar(L, "linha"); }
    inline int circulo(lua_State* L) { forma<3>(L); return anotar(L, "circulo"); }
    inline int triangulo(lua_State* L) { forma<6>(L); return anotar(L, "triangulo"); }
    inline int retangulo(lua_State* L) {
        forma<4>(L);
        luaL_argcheck(L, lua_tonumber(L, 3) > 0 && lua_tonumber(L, 4) > 0, 3, "tamanho inválido");
        return anotar(L, "retangulo");
    }
    inline int bitmap(lua_State* L) {
        coordenada(L, 1);
        coordenada(L, 2);
        luaL_checktype(L, 3, LUA_TTABLE);
        corValida(L, 4);
        luaL_argcheck(L, luaL_optinteger(L, 5, 1) > 0, 5, "escala inválida");
        return anotar(L, "bitmap");
    }
    inline int texto(lua_State* L) {
        coordenada(L, 1);
        coordenada(L, 2);
        const char* valor = luaL_checkstring(L, 3);
        corValida(L, 4);
        luaL_checkinteger(L, 5);
        const char* const lados[] = {"esquerda", "centro", "direita", nullptr};
        const int lado = luaL_checkoption(L, 6, "esquerda", lados);
        // A fonte do aparelho tem 6 pixels por caractere.
        int largura = 0;
        for (const char* c = valor; *c; ++c) largura += (*c & 0xc0) != 0x80 ? 6 : 0;
        const int x = int(lua_tonumber(L, 1)) - (lado == 1 ? largura / 2 : lado == 2 ? largura : 0);
        if (x < 0 || x + largura > 240 || lua_tonumber(L, 2) > 102) luaL_error(L, "texto fora da tela: %s", valor);
        registro().textos.emplace_back(valor);
        return anotar(L, "texto");
    }

    inline int rgb(lua_State* L) {
        uint32_t valor = 0;
        for (int i = 1; i <= 3; ++i) {
            const lua_Integer c = luaL_checkinteger(L, i);
            luaL_argcheck(L, c >= 0 && c <= 255, i, "de 0 a 255");
            valor = valor << 8 | uint32_t(c);
        }
        auto& r = registro();
        unsigned i = 0;
        while (i < r.totalCores && r.cores[i] != valor) ++i;
        if (i == 16) return luaL_error(L, "mais de 16 cores");
        if (i == r.totalCores) r.cores[r.totalCores++] = valor;
        lua_pushinteger(L, i);
        return 1;
    }

    inline int tom(lua_State* L) {
        const lua_Number hz = luaL_checknumber(L, 1), ms = luaL_checknumber(L, 2);
        if (hz < 100 || hz > 8000 || ms < 1 || ms > 1000) return luaL_error(L, "som fora da faixa");
        ++registro().sons;
        return 0;
    }

    inline int ler(lua_State* L) {
        if (lua_getfield(L, LUA_REGISTRYINDEX, "salvos") == LUA_TNIL) lua_newtable(L);
        return 1;
    }
    inline int gravar(lua_State* L) {
        luaL_checktype(L, 1, LUA_TTABLE);
        lua_settop(L, 1);
        lua_setfield(L, LUA_REGISTRYINDEX, "salvos");
        ++registro().gravacoes;
        lua_pushboolean(L, 1);
        return 1;
    }

    // Lê para um buffer fixo, porque os erros da Lua não chamam destrutores.
    inline int exigir(lua_State* L) {
        const char* nome = luaL_checkstring(L, 1);
        lua_settop(L, 1);
        luaL_getsubtable(L, LUA_REGISTRYINDEX, "carregados");
        if (lua_getfield(L, 2, nome) != LUA_TNIL) return 1;
        lua_pop(L, 1);
        static char codigo[16 * 1024];
        size_t tamanho = 0;
        {
            const std::string texto = lerArquivo(std::string("lib/") + nome + ".lua");
            if (texto.size() <= sizeof codigo) memcpy(codigo, texto.data(), tamanho = texto.size());
        }
        if (!tamanho) return luaL_error(L, "lib/%s.lua ausente ou acima de 16 KiB", nome);
        if (luaL_loadbufferx(L, codigo, tamanho, lua_pushfstring(L, "=lib/%s.lua", nome), "t")) return lua_error(L);
        lua_call(L, 0, 1);
        lua_pushvalue(L, -1);
        lua_setfield(L, 2, nome);
        return 1;
    }

    inline void registrar(lua_State* L) {
        auto& r = registro();
        const luaL_Reg tela[] = {{"limpar", limpar}, {"linha", linha}, {"circulo", circulo}, {"triangulo", triangulo},
                                 {"retangulo", retangulo}, {"bitmap", bitmap}, {"texto", texto}, {nullptr, nullptr}};
        lua_newtable(L);
        luaL_setfuncs(L, tela, 0);
        lua_setglobal(L, "tela");

        const struct { const char* nome; uint32_t valor; } tema[] = {
            {"fundo", 0x081010}, {"texto", 0xe6eff7}, {"secundario", 0x8c969c}, {"destaque", 0x3abeff},
            {"titulo", 0xffa600}, {"ativo", 0x42ff63}, {"perigo", 0xff3031}};
        r.totalCores = 0;
        lua_newtable(L);
        for (const auto& c : tema) {
            r.cores[r.totalCores] = c.valor;
            lua_pushinteger(L, r.totalCores++);
            lua_setfield(L, -2, c.nome);
        }
        lua_pushcfunction(L, rgb);
        lua_setfield(L, -2, "rgb");
        lua_setglobal(L, "cor");

        const luaL_Reg som[] = {{"tom", tom}, {nullptr, nullptr}};
        lua_newtable(L);
        luaL_setfuncs(L, som, 0);
        lua_setglobal(L, "som");
        const luaL_Reg salvos[] = {{"ler", ler}, {"gravar", gravar}, {nullptr, nullptr}};
        lua_newtable(L);
        luaL_setfuncs(L, salvos, 0);
        lua_setglobal(L, "salvos");
        lua_pushcfunction(L, exigir);
        lua_setglobal(L, "require");
        lua_pushcfunction(L, [](lua_State* estado) { lua_gc(estado, LUA_GCCOLLECT); return 0; });
        lua_setglobal(L, "coletarParaTeste");
    }

    inline bool abrir(Apps::MotorLua& motor, const std::string& antes = "", uint32_t semente = 7) {
        const std::string codigo = antes + lerArquivo("principal.lua");
        return motor.abrir(codigo.data(), codigo.size(), "=principal.lua", relogio, semente, registrar);
    }
}
