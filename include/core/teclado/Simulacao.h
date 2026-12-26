#pragma once
#include <stdint.h>
#include <string.h>
#include <strings.h>

namespace Simulacao {
    inline bool aceita(const char* nome) {
        const char* ext = strrchr(nome, '.');
        return ext && ext != nome && (!strcasecmp(ext, ".txt") ||
               !strcasecmp(ext, ".duck") || !strcasecmp(ext, ".ducky"));
    }

    struct Destaque {
        bool ativo = false;
        unsigned linha = 0;
        uint32_t desde = 0;

        void iniciar(uint32_t agora) {
            ativo = true;
            linha = 0;
            desde = agora;
        }

        bool avancar(uint32_t agora) {
            if (!ativo || agora - desde < 900) return false;
            desde = agora;
            ++linha;
            return true;
        }
    };
}
