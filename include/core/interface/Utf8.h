#pragma once
#include <string>

namespace Utf8 {
    // Valida escalares Unicode e avança exatamente um caractere UTF-8.
    inline bool caractere(const char*& p, const char* fim, bool controles = false) {
        const unsigned primeiro = static_cast<unsigned char>(*p++);
        if (primeiro < 0x80) return controles ? primeiro != 0 : primeiro >= 0x20 && primeiro != 0x7f;
        if (primeiro < 0xc2 || primeiro > 0xf4) return false;
        const unsigned extras = primeiro < 0xe0 ? 1 : primeiro < 0xf0 ? 2 : 3;
        unsigned valor = primeiro & (0x7f >> (extras + 1));
        for (unsigned i = 0; i < extras; ++i) {
            if (p == fim || (static_cast<unsigned char>(*p) & 0xc0) != 0x80) return false;
            valor = (valor << 6) | (static_cast<unsigned char>(*p++) & 0x3f);
        }
        const unsigned minimo[] = {0, controles ? 0x80u : 0xa0u, 0x800, 0x10000};
        return valor >= minimo[extras] && valor <= 0x10ffff && (valor < 0xd800 || valor > 0xdfff);
    }

    // Troca controles e sequências inválidas por "?", para textos recebidos de fora.
    inline std::string legivel(const std::string& texto) {
        std::string saida;
        saida.reserve(texto.size());
        const char* p = texto.data();
        const char* fim = p + texto.size();
        while (p != fim) {
            const char* inicio = p;
            if (caractere(p, fim)) saida.append(inicio, p);
            else saida += '?';
        }
        return saida;
    }
}
