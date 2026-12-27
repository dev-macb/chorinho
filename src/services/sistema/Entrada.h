#pragma once
#include <stddef.h>
#include <stdint.h>

namespace Entrada {
    constexpr unsigned colunas = 14;
    constexpr unsigned linhas = 4;

    enum Codigo : uint8_t { Enter = 0x28, Backspace = 0x2a, Tab = 0x2b };

    struct Tecla {
        uint64_t mascara;
        uint8_t base;
        uint8_t caractere;
    };

    struct Estado {
        bool enter;
        bool apagar;
        bool fn;
        uint8_t modificadores;
        const uint8_t* codigosHid;
        size_t quantidadeHid;
    };

    // Consultas ao teclado da iteração atual do loop. Os códigos HID ficam
    // disponíveis até a próxima chamada a M5Cardputer.update().
    unsigned quantidade();
    bool pressionada(char caractere);
    Estado estado();
    uint64_t mapa();
    // Índice menor que quantidade(), na ordem de leitura do teclado.
    Tecla tecla(unsigned indice);
}
