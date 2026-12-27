#include "ApiLua.h"
#include "SalvosLua.h"
#include <lua.hpp>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace Apps {
    using Forma = ApiLua::Forma;
    using Desenho = ApiLua::Desenho;

    static ApiLua& api(lua_State* L) { return *static_cast<ApiLua*>(*static_cast<void**>(lua_getextraspace(L))); }

    static int inteiro(lua_State* L, int i, int minimo, int maximo) {
        luaL_checktype(L, i, LUA_TNUMBER);
        const lua_Integer valor = luaL_checkinteger(L, i);
        luaL_argcheck(L, valor >= minimo && valor <= maximo, i, "valor fora da faixa");
        return int(valor);
    }

    static int medida(lua_State* L, int i, int minimo = -1024) {
        luaL_checktype(L, i, LUA_TNUMBER);
        const auto valor = lua_tonumber(L, i);
        luaL_argcheck(L, std::isfinite(valor) && valor >= minimo && valor <= 1024, i, "medida fora da faixa");
        return int(valor);
    }

    static bool cheio(lua_State* L, int i) {
        if (lua_isnoneornil(L, i)) return false;
        luaL_checktype(L, i, LUA_TBOOLEAN);
        return lua_toboolean(L, i);
    }

    static uint16_t cor(lua_State* L, int i, uint16_t padrao) {
        return lua_isnoneornil(L, i) ? padrao : uint16_t(inteiro(L, i, 0, 65535));
    }

    static const char* rotulo(lua_State* L, int i) {
        const int tipo = lua_type(L, i);
        luaL_argcheck(L, tipo == LUA_TSTRING || tipo == LUA_TNUMBER, i, "esperado texto ou número");
        size_t bytes;
        const char* texto = lua_tolstring(L, i, &bytes);
        luaL_argcheck(L, bytes <= 256 && !memchr(texto, 0, bytes), i, "texto inválido ou acima de 256 bytes");
        return texto;
    }

    static int tamanhoTexto(lua_State* L, int i) {
        return lua_isnoneornil(L, i) ? 1 : inteiro(L, i, 1, 4);
    }

    static int limpar(lua_State* L) {
        api(L).desenhar({Forma::Limpar, 0, 0, 0, 0, 0, 0, cor(L, 1, api(L).cores.fundo), false, nullptr});
        return 0;
    }

    static int texto(lua_State* L) {
        static const char* const opcoes[] = {"esquerda", "centro", "direita", nullptr};
        const int x = medida(L, 1), y = medida(L, 2);
        const char* valor = rotulo(L, 3);
        const auto tinta = cor(L, 4, api(L).cores.texto);
        const int tamanho = tamanhoTexto(L, 5);
        if (!lua_isnoneornil(L, 6)) luaL_checktype(L, 6, LUA_TSTRING);
        const int alinhamento = luaL_checkoption(L, 6, "esquerda", opcoes);
        if (!lua_isnoneornil(L, 6)) luaL_argcheck(L, lua_rawlen(L, 6) == strlen(opcoes[alinhamento]), 6, "alinhamento inválido");
        const int ajuste = alinhamento ? api(L).larguraTexto(valor, tamanho) / (alinhamento == 1 ? 2 : 1) : 0;
        api(L).desenhar({Forma::Texto, x - ajuste, y, tamanho, 0, 0, 0, tinta, false, valor});
        return 0;
    }

    static int larguraTexto(lua_State* L) {
        const char* valor = rotulo(L, 1);
        lua_pushinteger(L, api(L).larguraTexto(valor, tamanhoTexto(L, 2)));
        return 1;
    }

    static int linha(lua_State* L) {
        api(L).desenhar({Forma::Linha, medida(L, 1), medida(L, 2), medida(L, 3), medida(L, 4), 0, 0,
                         cor(L, 5, api(L).cores.texto), false, nullptr});
        return 0;
    }

    static int retangulo(lua_State* L) {
        const int largura = medida(L, 3, 1), altura = medida(L, 4, 1);
        const int raio = lua_isnoneornil(L, 7) ? 0 : inteiro(L, 7, 0, (largura < altura ? largura : altura) / 2);
        api(L).desenhar({Forma::Retangulo, medida(L, 1), medida(L, 2), largura, altura, raio, 0,
                         cor(L, 5, api(L).cores.texto), cheio(L, 6), nullptr});
        return 0;
    }

    static int circulo(lua_State* L) {
        api(L).desenhar({Forma::Circulo, medida(L, 1), medida(L, 2), medida(L, 3, 0), 0, 0, 0,
                         cor(L, 4, api(L).cores.texto), cheio(L, 5), nullptr});
        return 0;
    }

    static int triangulo(lua_State* L) {
        api(L).desenhar({Forma::Triangulo, medida(L, 1), medida(L, 2), medida(L, 3), medida(L, 4),
                         medida(L, 5), medida(L, 6), cor(L, 7, api(L).cores.texto), cheio(L, 8), nullptr});
        return 0;
    }

    static int bitmap(lua_State* L) {
        const int x = medida(L, 1), y = medida(L, 2);
        luaL_checktype(L, 3, LUA_TTABLE);
        const size_t linhas = lua_rawlen(L, 3);
        luaL_argcheck(L, linhas <= 64, 3, "bitmap aceita até 64 linhas");
        const auto tinta = cor(L, 4, api(L).cores.texto);
        const int escala = lua_isnoneornil(L, 5) ? 1 : inteiro(L, 5, 1, 8);
        for (size_t j = 0; j < linhas; ++j) {
            const int tipo = lua_rawgeti(L, 3, j + 1);
            luaL_argcheck(L, tipo == LUA_TSTRING && lua_rawlen(L, -1) <= 64, 3, "linha do bitmap inválida");
            size_t colunas;
            const char* pixels = lua_tolstring(L, -1, &colunas);
            for (size_t i = 0; i < colunas; ++i) {
                if (pixels[i] == '#') api(L).desenhar({Forma::Retangulo, x + int(i) * escala, y + int(j) * escala,
                                                      escala, escala, 0, 0, tinta, true, nullptr});
            }
            lua_pop(L, 1);
        }
        return 0;
    }

    static int rgb(lua_State* L) {
        const int r = inteiro(L, 1, 0, 255), g = inteiro(L, 2, 0, 255), b = inteiro(L, 3, 0, 255);
        lua_pushinteger(L, ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
        return 1;
    }

    static int pressionada(lua_State* L) {
        luaL_checktype(L, 1, LUA_TSTRING);
        size_t n;
        const char* nome = lua_tolstring(L, 1, &n);
        luaL_argcheck(L, n && n <= 8 && !memchr(nome, 0, n), 1, "nome de tecla inválido");
        lua_pushboolean(L, api(L).pressionada(nome));
        return 1;
    }

    static int agora(lua_State* L) {
        lua_pushnumber(L, api(L).agora());
        return 1;
    }

    static int sair(lua_State* L) { api(L).sair = true; return 0; }

    static int tom(lua_State* L) {
        const unsigned frequencia = inteiro(L, 1, 100, 8000);
        const unsigned duracao = inteiro(L, 2, 1, 1000);
        if (api(L).tocarTom) api(L).tocarTom(frequencia, duracao);
        return 0;
    }

    static int pararSom(lua_State* L) {
        if (api(L).pararSom) api(L).pararSom();
        return 0;
    }

    static int ler(lua_State* L) {
        if (api(L).salvos) return lerSalvos(L, *api(L).salvos);
        lua_newtable(L);
        return 1;
    }

    static int gravar(lua_State* L) {
        if (api(L).salvos) return gravarSalvos(L, *api(L).salvos);
        lua_pushboolean(L, false);
        lua_pushliteral(L, "dados salvos indisponíveis");
        return 2;
    }

    static int imprimir(lua_State* L) {
        const int total = lua_gettop(L);
        for (int i = 1; i <= total && i <= 8; ++i) {
            size_t bytes;
            const char* texto = luaL_tolstring(L, i, &bytes);
            if (i != 1) api(L).imprimir("\t", 1);
            api(L).imprimir(texto, bytes > 128 ? 128 : bytes);
            lua_pop(L, 1);
        }
        api(L).imprimir("\n", 1);
        return 0;
    }

    static int require(lua_State* L) {
        luaL_checktype(L, 1, LUA_TSTRING);
        size_t n;
        const char* nome = lua_tolstring(L, 1, &n);
        luaL_argcheck(L, n && n <= 32, 1, "nome de módulo inválido");
        for (size_t i = 0; i < n; ++i) {
            const char c = nome[i];
            luaL_argcheck(L, (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                          (c >= '0' && c <= '9') || c == '_' || c == '-', 1, "nome de módulo inválido");
        }

        lua_settop(L, 1);
        lua_pushvalue(L, 1);
        const int tipo = lua_rawget(L, lua_upvalueindex(1));
        if (tipo == LUA_TLIGHTUSERDATA) return luaL_error(L, "dependência circular em %s", nome);
        if (tipo != LUA_TNIL) return 1;
        lua_pop(L, 1);
        if (!api(L).carregando) return luaL_error(L, "carregue módulos durante a abertura do app");
        if (api(L).modulos >= 8) return luaL_error(L, "limite de 8 módulos");

        char arquivo[43];
        snprintf(arquivo, sizeof arquivo, "@lib/%s.lua", nome);
        const char* falha;
        int compilado = LUA_ERRFILE;
        {
            CodigoLua codigo;
            falha = api(L).lerModulo(nome, codigo);
            // luaL_loadbufferx protege o parser e devolve o erro antes de liberarmos a fonte.
            if (!falha) compilado = luaL_loadbufferx(L, codigo.texto.get(), codigo.tamanho, arquivo, "t");
        }
        if (falha) return luaL_error(L, "lib/%s.lua: %s", nome, falha);
        if (compilado != LUA_OK) return lua_error(L);
        lua_pushvalue(L, 1);
        lua_pushlightuserdata(L, nullptr);
        lua_rawset(L, lua_upvalueindex(1));
        ++api(L).modulos;
        const bool ok = lua_pcall(L, 0, 1, 0) == LUA_OK;
        if (ok && lua_isnil(L, -1)) {
            lua_pop(L, 1);
            lua_pushboolean(L, true);
        }
        lua_pushvalue(L, 1);
        if (ok) lua_pushvalue(L, 2);
        else lua_pushnil(L);
        lua_rawset(L, lua_upvalueindex(1));
        if (ok) return 1;
        --api(L).modulos;
        return lua_error(L);
    }

    static void numero(lua_State* L, const char* nome, int valor) {
        lua_pushinteger(L, valor);
        lua_setfield(L, -2, nome);
    }

    void ApiLua::registrar(lua_State* L) {
        const luaL_Reg tela[] = {{"limpar", limpar}, {"texto", texto}, {"larguraTexto", Apps::larguraTexto}, {"linha", linha},
            {"retangulo", retangulo}, {"circulo", circulo}, {"triangulo", triangulo}, {"bitmap", bitmap}, {nullptr, nullptr}};
        luaL_newlib(L, tela);
        numero(L, "largura", larguraQuadro);
        numero(L, "altura", alturaQuadro);
        lua_setglobal(L, "tela");

        const auto& cores = api(L).cores;
        const luaL_Reg cor[] = {{"rgb", rgb}, {nullptr, nullptr}};
        luaL_newlib(L, cor);
        numero(L, "fundo", cores.fundo);
        numero(L, "texto", cores.texto);
        numero(L, "secundario", cores.secundario);
        numero(L, "destaque", cores.destaque);
        numero(L, "titulo", cores.titulo);
        numero(L, "ativo", cores.ativo);
        numero(L, "perigo", cores.perigo);
        lua_setglobal(L, "cor");

        const luaL_Reg teclado[] = {{"pressionada", Apps::pressionada}, {nullptr, nullptr}};
        luaL_newlib(L, teclado);
        lua_setglobal(L, "teclado");
        const luaL_Reg som[] = {{"tom", tom}, {"parar", Apps::pararSom}, {nullptr, nullptr}};
        luaL_newlib(L, som);
        lua_setglobal(L, "som");
        const luaL_Reg salvos[] = {{"ler", ler}, {"gravar", gravar}, {nullptr, nullptr}};
        luaL_newlib(L, salvos);
        lua_setglobal(L, "salvos");
        const luaL_Reg tempo[] = {{"agora", Apps::agora}, {nullptr, nullptr}};
        luaL_newlib(L, tempo);
        lua_setglobal(L, "tempo");
        const luaL_Reg app[] = {{"sair", Apps::sair}, {nullptr, nullptr}};
        luaL_newlib(L, app);
        numero(L, "api", 1);
        lua_setglobal(L, "app");

        lua_newtable(L);
        lua_pushcclosure(L, require, 1);
        lua_setglobal(L, "require");
        lua_pushcfunction(L, Apps::imprimir);
        lua_setglobal(L, "print");
    }
}
