#pragma once
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <strings.h>

namespace Mp3 {
    inline bool aceita(const char* nome) {
        const char* ext = strrchr(nome, '.');
        return ext && ext != nome && !strcasecmp(ext, ".mp3");
    }

    bool abrir(FILE* arquivo, unsigned& hz, unsigned& canais, uint64_t& total);
    unsigned ler(int16_t* destino, unsigned quadros);
    unsigned progresso();
    void fechar();
}
