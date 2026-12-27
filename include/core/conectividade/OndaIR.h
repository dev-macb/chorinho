#pragma once
#include "Infravermelho.h"
#include <cstring>
#include <initializer_list>
#include <vector>

namespace Infravermelho {
    // Sequência no formato do RMT: 15 bits de duração em µs e o nível no bit mais alto.
    struct Onda {
        // Cinco blocos de 48 itens, com duas durações por item e uma reservada ao marcador de fim.
        static constexpr size_t limite = 5 * 48 * 2 - 1;
        static constexpr uint16_t marca = 0x8000, duracaoMaxima = 0x7fff;

        uint32_t frequencia = 38000;
        uint8_t ciclo = 33;
        std::vector<uint16_t> pulsos;

        bool pronto() const { return !pulsos.empty() && pulsos.size() <= limite; }

        // Uma duração maior que 15 bits ocupa várias posições com o mesmo nível.
        void incluir(bool ligado, uint32_t duracao) {
            while (duracao && pulsos.size() <= limite) {
                const uint16_t parte = duracao < duracaoMaxima ? duracao : duracaoMaxima;
                pulsos.push_back(parte | (ligado ? marca : 0));
                duracao -= parte;
            }
        }

        uint32_t duracaoMs() const {
            uint32_t total = 0;
            for (const auto pulso : pulsos) total += pulso & duracaoMaxima;
            return (total + 999) / 1000;
        }
    };

    inline Onda criarOnda(Codigo codigo) {
        Onda onda;
        for (const auto pulso : codificarNec(codigo)) {
            onda.incluir(true, pulso.marca);
            onda.incluir(false, pulso.espaco);
        }
        return onda;
    }

    namespace Detalhe {
        struct Tempos { uint16_t marcaInicial, espacoInicial, marca, zero, um; };

        inline void incluirBytes(Onda& onda, const Tempos& t, std::initializer_list<uint8_t> bytes) {
            onda.incluir(true, t.marcaInicial);
            onda.incluir(false, t.espacoInicial);
            for (const auto byte : bytes)
                for (unsigned bit = 0; bit < 8; ++bit) {
                    onda.incluir(true, t.marca);
                    onda.incluir(false, byte & (1u << bit) ? t.um : t.zero);
                }
            onda.incluir(true, t.marca);
        }

        // A Sony só aceita o comando depois de três quadros, um a cada 45 ms.
        inline void incluirSirc(Onda& onda, uint32_t endereco, uint32_t comando, unsigned bits) {
            const uint32_t dados = comando | endereco << 7;
            onda.frequencia = 40000;
            for (unsigned quadro = 0; quadro < 3; ++quadro) {
                uint32_t duracao = 3000;
                onda.incluir(true, 2400);
                onda.incluir(false, 600);
                for (unsigned bit = 0; bit < bits; ++bit) {
                    const uint32_t marca = dados & (uint32_t(1) << bit) ? 1200 : 600;
                    onda.incluir(true, marca);
                    onda.incluir(false, 600);
                    duracao += marca + 600;
                }
                if (quadro < 2) onda.incluir(false, 45000 - duracao);
            }
        }
    }

    // Recebe o nome do protocolo como nos arquivos do Flipper Zero. Recusa o que não sabe transmitir.
    inline bool codificar(const char* protocolo, uint32_t endereco, uint32_t comando, Onda& onda) {
        using namespace Detalhe;
        constexpr Tempos nec{9000, 4500, 560, 560, 1690}, samsung{4500, 4500, 550, 550, 1650};
        const uint8_t e = endereco, c = comando;
        onda = {};
        if (!strcmp(protocolo, "NECext")) {
            if (endereco > 0xffff || comando > 0xffff) return false;
            incluirBytes(onda, nec, {e, uint8_t(endereco >> 8), c, uint8_t(comando >> 8)});
            return true;
        }
        const bool curto = endereco <= 0xff && comando <= 0xff;
        if (!strcmp(protocolo, "NEC") && curto) {
            incluirBytes(onda, nec, {e, uint8_t(~e), c, uint8_t(~c)});
            return true;
        }
        if (!strcmp(protocolo, "Samsung32") && curto) {
            incluirBytes(onda, samsung, {e, e, c, uint8_t(~c)});
            return true;
        }
        const unsigned bits = !strcmp(protocolo, "SIRC") ? 12 : !strcmp(protocolo, "SIRC15") ? 15 :
                              !strcmp(protocolo, "SIRC20") ? 20 : 0;
        if (!bits || comando > 0x7f || endereco >> (bits - 7)) return false;
        incluirSirc(onda, endereco, comando, bits);
        return true;
    }
}
