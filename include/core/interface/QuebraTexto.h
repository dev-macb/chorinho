#pragma once
#include <cstddef>
#include <cstring>

namespace Menu {
    // Copia para "linha" o começo do texto que cabe e devolve onde a próxima linha começa.
    // Sem "palavras", quebra em qualquer caractere. Nunca divide um caractere UTF-8.
    template<size_t N, typename Cabe>
    const char* quebrarLinha(const char* texto, char (&linha)[N], Cabe cabe, bool palavras) {
        static_assert(N > 4, "A linha precisa comportar um caractere UTF-8");
        size_t tamanho = 0, espaco = 0;
        while (texto[tamanho] && texto[tamanho] != '\n') {
            size_t bytes = 1;
            while ((texto[tamanho + bytes] & 0xc0) == 0x80) ++bytes;
            if (tamanho + bytes >= N) break;
            memcpy(linha + tamanho, texto + tamanho, bytes);
            linha[tamanho + bytes] = 0;
            if (tamanho && !cabe(linha)) {
                if (espaco) tamanho = espaco;
                break;
            }
            if (palavras && tamanho && texto[tamanho] == ' ') espaco = tamanho;
            tamanho += bytes;
        }
        linha[tamanho] = 0;
        texto += tamanho;
        if (*texto == '\n') return texto + 1;
        while (palavras && *texto == ' ') ++texto;
        return texto;
    }
}
