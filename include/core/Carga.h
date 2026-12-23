#pragma once
#include <stdint.h>

namespace Energia {
    // Quadros USB podem faltar por alguns ciclos sem que o cabo tenha saído.
    class UsbAtivo {
        uint32_t ultimo = 0;
        bool ativo = false;
    public:
        bool atualizar(uint32_t agora, bool recebeuQuadro) {
            if (recebeuQuadro) {
                ultimo = agora;
                ativo = true;
            } else if (agora - ultimo >= 500) {
                ativo = false;
            }
            return ativo;
        }
    };

    // Uma amostra por segundo. Compara médias de 5 s para reduzir ruído do ADC.
    class Tendencia {
        int soma = 0, amostras = 0, base = 0, pico = 0;
        unsigned semAlta = 0;
        bool ativa = false;
    public:
        bool medir(int mv) {
            if (mv < 2600 || mv > 4400) {
                *this = Tendencia{};
                return false;
            }
            soma += mv;
            if (++amostras < 5) return ativa;
            const int media = soma / amostras;
            soma = amostras = 0;
            if (!base) base = pico = media;
            if (ativa) {
                if (media + 25 <= pico || ++semAlta >= 18) {
                    ativa = false;
                    base = pico = media;
                    semAlta = 0;
                } else if (media >= pico + 5) {
                    pico = media;
                    semAlta = 0;
                }
            } else if (media < base || ++semAlta > 12) {
                base = media;
                semAlta = 0;
            } else if (media >= base + 30) {
                ativa = true;
                pico = media;
                semAlta = 0;
            }
            return ativa;
        }
    };
}
