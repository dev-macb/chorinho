#pragma once
#include "Pasta.h"

namespace Cartao {
    struct Entrada {
        char nome[256];
        bool diretorio;
    };

    // Agrupa letras acentuadas do português sem modificar os nomes no cartão.
    inline unsigned letra(const char*& texto) {
        unsigned c = static_cast<unsigned char>(*texto++);
        if (c >= 'A' && c <= 'Z') return c + ('a' - 'A');
        if (c == 0xc3 && (*texto & 0xc0) == 0x80) {
            c = static_cast<unsigned char>(*texto++) | 0x20;
            if (c <= 0xa5) return 'a';
            if (c == 0xa7) return 'c';
            if (c >= 0xa8 && c <= 0xab) return 'e';
            if (c >= 0xac && c <= 0xaf) return 'i';
            if (c == 0xb1) return 'n';
            if (c >= 0xb2 && c <= 0xb6) return 'o';
            if (c >= 0xb9 && c <= 0xbc) return 'u';
        }
        return c;
    }

    inline int comparar(const Entrada& a, const Entrada& b) {
        if (a.diretorio != b.diretorio) return a.diretorio ? -1 : 1;
        const char* x = a.nome;
        const char* y = b.nome;
        while (*x && *y) {
            const int diferenca = int(letra(x)) - int(letra(y));
            if (diferenca) return diferenca;
        }
        if (*x || *y) return *x ? 1 : -1;
        return strcmp(a.nome, b.nome);
    }

    // Mantém os primeiros ou os últimos itens em ordem crescente.
    struct Faixa {
        Entrada* itens;
        unsigned limite;
        unsigned quantidade;

        void incluir(const Entrada& item, bool ultimos) {
            if (!limite) return;
            unsigned pos = 0;
            while (pos < quantidade && comparar(itens[pos], item) < 0) ++pos;
            if (quantidade == limite) {
                if (ultimos) {
                    if (!pos) return;
                    memmove(itens, itens + 1, (pos - 1) * sizeof(Entrada));
                    itens[pos - 1] = item;
                    return;
                }
                if (pos == limite) return;
                --quantidade;
            }
            memmove(itens + pos + 1, itens + pos, (quantidade - pos) * sizeof(Entrada));
            itens[pos] = item;
            ++quantidade;
        }
    };
}
