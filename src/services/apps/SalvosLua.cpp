#include "SalvosLua.h"
#include <core/apps/JsonApps.h>
#include <lua.hpp>
#include <cmath>
#include <cstdio>

namespace Apps {
    class EscritorSalvos {
        static constexpr unsigned profundidade = 4;
        char* buffer;
        size_t usados = 0;
        const void* visitadas[profundidade];
        const char* erro = nullptr;

        bool falhar(const char* motivo) { erro = motivo; return false; }

        bool adicionar(const char* texto, size_t bytes) {
            if (bytes > limiteSalvos - usados) return falhar("dados acima de 4 KiB");
            memcpy(buffer + usados, texto, bytes);
            usados += bytes;
            return true;
        }
        bool adicionar(const char* texto) { return adicionar(texto, strlen(texto)); }

        bool texto(lua_State* L, int i) {
            size_t tamanho;
            const char* p = lua_tolstring(L, i, &tamanho);
            if (tamanho > limiteSalvos - usados || !adicionar("\"")) return falhar("dados acima de 4 KiB");
            const char* fim = p + tamanho;
            while (p != fim) {
                const char* inicio = p;
                if (!Detalhe::caractere(p, fim, true)) return falhar("texto inválido nos dados salvos");
                const auto c = static_cast<unsigned char>(*inicio);
                if (c == '"' || c == '\\') {
                    const char escape[] = {'\\', char(c)};
                    if (!adicionar(escape, sizeof escape)) return false;
                } else if (c < 0x20) {
                    char escape[7];
                    snprintf(escape, sizeof escape, "\\u%04x", unsigned(c));
                    if (!adicionar(escape, 6)) return false;
                } else if (!adicionar(inicio, p - inicio)) return false;
            }
            return adicionar("\"");
        }

        bool numero(lua_State* L, int i) {
            char valor[32];
            if (lua_isinteger(L, i)) {
                snprintf(valor, sizeof valor, "%ld", long(lua_tointeger(L, i)));
            } else {
                const auto real = lua_tonumber(L, i);
                if (!std::isfinite(real)) return falhar("número não finito");
                snprintf(valor, sizeof valor, "%.9g", double(real));
                if (!strpbrk(valor, ".eE")) strcat(valor, ".0");
            }
            return adicionar(valor);
        }

        bool tabela(lua_State* L, int i, unsigned nivel) {
            if (nivel == profundidade) return falhar("mais de quatro níveis de tabelas");
            const void* identidade = lua_topointer(L, i);
            for (unsigned j = 0; j < nivel; ++j)
                if (visitadas[j] == identidade) return falhar("tabela com ciclo");
            visitadas[nivel] = identidade;

            const int topo = lua_gettop(L);
            size_t total = 0, ultimo = 0;
            bool temTexto = false;
            lua_pushnil(L);
            while (lua_next(L, i)) {
                ++total;
                if (total > limiteSalvos / 2) { lua_settop(L, topo); return falhar("dados acima de 4 KiB"); }
                if (lua_type(L, -2) == LUA_TSTRING) temTexto = true;
                else {
                    const auto chave = lua_tointeger(L, -2);
                    if (!lua_isinteger(L, -2) || chave <= 0 || chave > int(limiteSalvos / 2)) {
                        lua_settop(L, topo);
                        return falhar("chave de tabela inválida");
                    }
                    if (size_t(chave) > ultimo) ultimo = size_t(chave);
                }
                lua_pop(L, 1);
            }
            if (ultimo && (temTexto || ultimo != total)) return falhar("lista deve ser contínua e sem chaves de texto");

            bool ok = adicionar(ultimo ? "[" : "{");
            if (ultimo) {
                for (size_t j = 1; ok && j <= total; ++j) {
                    lua_rawgeti(L, i, j);
                    ok = (j == 1 || adicionar(",")) && valor(L, topo + 1, nivel + 1);
                    lua_pop(L, 1);
                }
            } else {
                bool primeiro = true;
                lua_pushnil(L);
                while (ok && lua_next(L, i)) {
                    ok = (primeiro || adicionar(",")) && texto(L, -2) && adicionar(":") && valor(L, topo + 2, nivel + 1);
                    lua_pop(L, 1);
                    primeiro = false;
                }
            }
            lua_settop(L, topo);
            return ok && adicionar(ultimo ? "]" : "}");
        }

        bool valor(lua_State* L, int i, unsigned nivel) {
            switch (lua_type(L, i)) {
                case LUA_TTABLE: return tabela(L, i, nivel);
                case LUA_TSTRING: return texto(L, i);
                case LUA_TNUMBER: return numero(L, i);
                case LUA_TBOOLEAN: return adicionar(lua_toboolean(L, i) ? "true" : "false");
                default: return falhar("valor incompatível com os dados salvos");
            }
        }

    public:
        explicit EscritorSalvos(char* saida) : buffer(saida) {}
        const char* escrever(lua_State* L, size_t& bytes) {
            if (!tabela(L, 1, 0)) return erro;
            bytes = usados;
            return nullptr;
        }
    };

    int gravarSalvos(lua_State* L, DadosSalvos& dados) {
        const char* motivo = nullptr;
        if (!lua_istable(L, 1)) motivo = "esperada uma tabela";
        else if (!lua_checkstack(L, 12)) motivo = "sem memória para os dados salvos";
        else {
            auto* buffer = static_cast<char*>(lua_newuserdatauv(L, limiteSalvos, 0));
            size_t bytes = 0;
            motivo = EscritorSalvos(buffer).escrever(L, bytes);
            if (!motivo) {
                dados.json.assign(buffer, bytes);
                dados.pendente = true;
            }
        }
        lua_pushboolean(L, !motivo);
        if (!motivo) return 1;
        lua_pushstring(L, motivo);
        return 2;
    }

    static bool valido(JsonVariantConst valor) {
        if (valor.is<JsonObjectConst>()) {
            for (auto item : valor.as<JsonObjectConst>()) if (!valido(item.value())) return false;
            return true;
        }
        if (valor.is<JsonArrayConst>()) {
            for (auto item : valor.as<JsonArrayConst>()) if (!valido(item)) return false;
            return true;
        }
        return valor.is<JsonString>() || valor.is<bool>() || (valor.is<float>() && std::isfinite(valor.as<float>()));
    }

    static void empilhar(lua_State* L, JsonVariantConst valor) {
        if (valor.is<JsonObjectConst>()) {
            lua_createtable(L, 0, valor.size());
            for (auto item : valor.as<JsonObjectConst>()) {
                const auto chave = item.key();
                lua_pushlstring(L, chave.c_str(), chave.size());
                empilhar(L, item.value());
                lua_rawset(L, -3);
            }
        } else if (valor.is<JsonArrayConst>()) {
            lua_createtable(L, valor.size(), 0);
            lua_Integer i = 0;
            for (auto item : valor.as<JsonArrayConst>()) {
                empilhar(L, item);
                lua_rawseti(L, -2, ++i);
            }
        } else if (valor.is<JsonString>()) {
            const auto texto = valor.as<JsonString>();
            lua_pushlstring(L, texto.c_str(), texto.size());
        } else if (valor.is<bool>()) lua_pushboolean(L, valor.as<bool>());
        else if (valor.is<lua_Integer>()) lua_pushinteger(L, valor.as<lua_Integer>());
        else lua_pushnumber(L, valor.as<lua_Number>());
    }

    static int empilharDados(lua_State* L) {
        const auto& doc = *static_cast<const JsonDocument*>(lua_touserdata(L, 1));
        empilhar(L, doc.as<JsonVariantConst>());
        return 1;
    }

    int lerSalvos(lua_State* L, const DadosSalvos& dados) {
        luaL_checkstack(L, 12, "sem memória para os dados salvos");
        int resultado = LUA_OK;
        bool lido;
        {
            JsonDocument doc;
            lido = dados.json.size() <= limiteSalvos && Detalhe::SintaxeJson(dados.json, true).ler(doc) &&
                   valido(doc.as<JsonVariantConst>());
            if (lido) {
                lua_pushcfunction(L, empilharDados);
                lua_pushlightuserdata(L, &doc);
                resultado = lua_pcall(L, 1, 1, 0);
            }
        }
        if (resultado != LUA_OK) return lua_error(L);
        if (!lido) lua_newtable(L);
        return 1;
    }
}
