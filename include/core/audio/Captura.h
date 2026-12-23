#pragma once
#include <cmath>
#include <unistd.h>
#include <cstdint>

namespace Captura {
    constexpr unsigned hz = 16000, bloco = 512, bandas = 28;

    inline bool cabecalho(int fd, uint32_t bytes) {
        uint8_t h[44] = {'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',
            16,0,0,0,1,0,1,0,0,0,0,0,0,0,0,0,2,0,16,0,'d','a','t','a'};
        auto campo = [&](unsigned pos, uint32_t valor) {
            for (unsigned i = 0; i < 4; ++i) h[pos+i] = uint8_t(valor >> (8*i));
        };
        campo(4, 36 + bytes);
        campo(24, hz);
        campo(28, hz * 2);
        campo(40, bytes);
        return lseek(fd, 0, SEEK_SET) == 0 && write(fd, h, sizeof h) == sizeof h;
    }

    // FFT de 256 pontos com janela de Hann. Cada barra agrupa bins vizinhos.
    struct Espectro {
        static constexpr unsigned n = 256;
        float real[n], imag[n], seno[n], janela[n];
        uint8_t barras[bandas] = {};

        Espectro() {
            for (unsigned i = 0; i < n; ++i) {
                const float fase = 6.2831853f * i / n;
                seno[i] = sinf(fase);
                janela[i] = 0.5f - 0.5f * cosf(fase);
            }
        }

        void analisar(const int16_t* sinal) {
            for (unsigned i = 0, j = 0; i < n; ++i) {
                real[j] = sinal[i] * janela[i];
                imag[j] = 0;
                unsigned bit = n / 2;
                while (bit && (j & bit)) { j ^= bit; bit >>= 1; }
                j ^= bit;
            }
            for (unsigned passo = 2; passo <= n; passo *= 2) {
                for (unsigned i = 0; i < n; i += passo) {
                    for (unsigned k = 0; k < passo / 2; ++k) {
                        const unsigned a = i + k, b = a + passo / 2, fase = k * n / passo;
                        const float c = seno[fase + n / 4], s = seno[fase];
                        const float x = real[b] * c + imag[b] * s;
                        const float y = imag[b] * c - real[b] * s;
                        real[b] = real[a] - x; imag[b] = imag[a] - y;
                        real[a] += x; imag[a] += y;
                    }
                }
            }
            for (unsigned i = 0; i < bandas; ++i) {
                float pico = 0;
                for (unsigned k = 1 + i * 127 / bandas; k < 1 + (i + 1) * 127 / bandas; ++k)
                    pico = fmaxf(pico, real[k]*real[k] + imag[k]*imag[k]);
                const float nivel = 7 * log10f(1 + pico / 1000000);
                barras[i] = uint8_t(fminf(46, fmaxf(nivel, barras[i] - 4.0f)));
            }
        }
    };
}
