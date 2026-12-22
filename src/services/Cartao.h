#pragma once
#include <core/Pasta.h>

namespace Cartao {
    struct Entrada {
        char nome[256];
        bool diretorio;
    };
    struct Dados {
        uint64_t total, usado;
        Pasta pasta;
        Entrada entradas[porPagina];
        unsigned quantidade;
        bool mais;
        const Entrada& atual() const { return entradas[pasta.indice()]; }
    };
    const Dados& dados();
    bool montar();
    bool presente();
    void fechar();
    bool listar();
    bool mover(bool abaixo);
    bool tamanho(uint64_t& bytes);
    bool entrar();
    bool subir();
}
