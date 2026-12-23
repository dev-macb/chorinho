#pragma once
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <strings.h>

namespace Wav {
    inline bool aceita(const char* nome) {
        const char* ext = strrchr(nome, '.');
        return ext && ext != nome && !strcasecmp(ext, ".wav");
    }

    struct Faixa {
        uint32_t hz, bytes;
        unsigned canais, bits;
        unsigned quadro() const { return canais * (bits / 8); }
        unsigned taxa() const { return hz * quadro(); }
    };

    inline uint32_t u16(const uint8_t* p) { return p[0] | (p[1] << 8); }
    inline uint32_t u32(const uint8_t* p) { return u16(p) | (u16(p + 2) << 16); }

    // Posiciona o arquivo no primeiro quadro PCM sem carregar a faixa inteira.
    inline bool ler(FILE* f, Faixa& faixa) {
        uint8_t b[16];
        if (!f || fseek(f, 0, SEEK_END)) return false;
        const long tamanho = ftell(f);
        if (tamanho < 44 || fseek(f, 0, SEEK_SET) || fread(b, 1, 12, f) != 12 ||
            memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4)) return false;
        const uint32_t riff = u32(b + 4);
        if (riff < 36 || riff > uint32_t(tamanho - 8)) return false;
        Faixa pcm{};
        uint32_t restante = riff - 4;
        for (unsigned i = 0; i < 128 && restante >= 8; ++i) {
            if (fread(b, 1, 8, f) != 8) return false;
            restante -= 8;
            const uint32_t n = u32(b + 4);
            if (n > restante) return false;
            if (!memcmp(b, "data", 4)) {
                if (!pcm.hz || !n || n % pcm.quadro()) return false;
                pcm.bytes = n;
                faixa = pcm;
                return true;
            }
            const uint32_t salto = n + (n & 1);
            if (salto > restante) return false;
            restante -= salto;
            const bool formato = !memcmp(b, "fmt ", 4);
            if (formato) {
                if (n < 16 || fread(b, 1, 16, f) != 16 || u16(b) != 1) return false;
                pcm = {u32(b + 4), 0, u16(b + 2), u16(b + 14)};
                if (pcm.hz < 8000 || pcm.hz > 48000 || (pcm.canais != 1 && pcm.canais != 2) ||
                    (pcm.bits != 8 && pcm.bits != 16) || u16(b + 12) != pcm.quadro() ||
                    u32(b + 8) != pcm.taxa()) return false;
            }
            if (fseek(f, salto - (formato ? 16 : 0), SEEK_CUR)) return false;
        }
        return false;
    }
}
