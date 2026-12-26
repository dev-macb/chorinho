#pragma once
#include <stdint.h>

namespace Energia {
    enum class Carga { SemIndicacao, Estimada, Confirmada };

    struct Bateria {
        int mv = 0;
        int nivel = -1;
        Carga carga = Carga::SemIndicacao;
        bool usbAtivo = false;
        bool estabilizando = false;

        bool valida() const { return nivel >= 0 && nivel <= 100; }
        bool temIndicacaoCarga() const { return carga != Carga::SemIndicacao; }
        bool alimentacaoDetectada() const { return usbAtivo || temIndicacaoCarga(); }
        bool operator!=(const Bateria& outra) const {
            return mv != outra.mv || nivel != outra.nivel || carga != outra.carga ||
                   usbAtivo != outra.usbAtivo || estabilizando != outra.estabilizando;
        }
    };

    inline bool tensaoValida(int mv) { return mv >= 2600 && mv <= 4400; }

    inline int nivelEstimado(int mv) {
        if (!tensaoValida(mv)) return -1;
        // Mesma estimativa linear do M5Unified 0.3.1 para o Cardputer.
        if (mv <= 3300) return 0;
        if (mv >= 4100) return 100;
        return (mv - 3300) / 8;
    }

    class NivelEmDescarga {
        bool alimentacaoDetectada = false;
        bool aguardando = false;
        uint32_t desde = 0;

    public:
        int atualizar(uint32_t agora, int mv, bool alimentada) {
            if (alimentada) {
                alimentacaoDetectada = true;
                aguardando = false;
                return -1;
            }
            if (alimentacaoDetectada) {
                alimentacaoDetectada = false;
                aguardando = true;
                desde = agora;
            }
            if (aguardando && agora - desde >= 10000) aguardando = false;
            return aguardando ? -1 : nivelEstimado(mv);
        }

        bool estabilizando() const { return aguardando; }
    };

    class MedicaoBateria {
        int amostras[3] = {};
        unsigned proxima = 0, falhas = 0;
        int filtrada = 0;

    public:
        int tensao() const { return filtrada; }

        void amostrar(int mv) {
            if (!tensaoValida(mv)) {
                if (++falhas >= 3) *this = {};
                return;
            }
            falhas = 0;
            if (!filtrada) {
                for (auto& amostra : amostras) amostra = mv;
            }
            amostras[proxima] = mv;
            proxima = (proxima + 1) % 3;
            const int a = amostras[0], b = amostras[1], c = amostras[2];
            const int menor = a < b ? a : b;
            const int maior = a < b ? b : a;
            filtrada = c < menor ? menor : c > maior ? maior : c;
        }
    };

    // Retém a última enumeração USB por 500 ms.
    class UsbAtivo {
        uint32_t ultimo = 0;
        bool ativo = false;
    public:
        bool atualizar(uint32_t agora, bool enumerado) {
            if (enumerado) {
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
        void reancorar() { soma = amostras = base = pico = 0; }

        bool medir(int mv, bool estavel = true) {
            if (!tensaoValida(mv)) {
                *this = Tendencia{};
                return false;
            }
            if (!estavel) return ativa;
            soma += mv;
            if (++amostras < 5) return ativa;
            const int media = soma / amostras;
            soma = amostras = 0;
            if (!base) {
                base = pico = media;
                return ativa;
            }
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
