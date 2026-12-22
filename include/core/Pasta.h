#pragma once
#include <cstring>
#include <cstdint>

namespace Cartao {
    constexpr unsigned porPagina = 4;
    struct Pasta {
        char caminho[256] = "/sd";
        unsigned linha = 0;
        unsigned superiores[32] = {};
        unsigned nivel = 0;
        // A raiz do reprodutor não tem um nível superior navegável.
        static Pasta audio() {
            Pasta pasta;
            strcpy(pasta.caminho, "/sd/audio");
            return pasta;
        }

        unsigned inicio() const { return linha / porPagina * porPagina; }
        unsigned indice() const { return linha % porPagina; }

        bool entrar(const char* nome) {
            if (!*nome || strchr(nome, '/') || strchr(nome, 92) ||
                !strcmp(nome, ".") || !strcmp(nome, "..")) return false;
            if (nivel >= 32 || strlen(caminho) + strlen(nome) + 2 > sizeof caminho) return false;
            superiores[nivel++] = linha;
            strcat(caminho, "/");
            strcat(caminho, nome);
            linha = 0;
            return true;
        }
        bool subir() {
            if (!nivel) return false;
            *strrchr(caminho, '/') = 0;
            linha = superiores[--nivel];
            return true;
        }
    };

    inline unsigned trecho(const char* nome, unsigned limite) {
        unsigned n = 0;
        while (nome[n] && limite--) {
            ++n;
            while ((nome[n] & 0xc0) == 0x80) ++n;
        }
        return n;
    }
}
