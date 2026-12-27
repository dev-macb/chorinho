#include <core/conectividade/TvBGone.h>

namespace Infravermelho {
namespace TvBGone {
    namespace {
        struct CodigoTv {
            uint32_t frequencia;
            uint8_t pares, bitsPorPar;
            const uint16_t* tempos;
            uint8_t dados[51];

            unsigned indice(unsigned par) const {
                const unsigned posicao = par * bitsPorPar;
                const unsigned inicio = posicao / 8, fimNoByte = posicao % 8 + bitsPorPar;
                // Um índice pode cruzar a fronteira do byte.
                unsigned janela = unsigned(dados[inicio]) << 8;
                if (fimNoByte > 8) janela |= dados[inicio + 1];
                return (janela >> (16 - fimNoByte)) & ((1u << bitsPorPar) - 1);
            }
        };

#include "CodigosTvBGone.inc"
    }

    unsigned total(Regiao regiao) {
        return regiao == Regiao::Europa ? sizeof codigosEuropa / sizeof *codigosEuropa :
                                         sizeof codigosAmericas / sizeof *codigosAmericas;
    }

    Onda onda(Regiao regiao, unsigned posicao) {
        Onda resultado;
        if (posicao >= total(regiao)) return resultado;
        const auto* indices = regiao == Regiao::Europa ? codigosEuropa : codigosAmericas;
        const auto& codigo = codigosTv[indices[posicao]];
        resultado.frequencia = codigo.frequencia;
        for (unsigned par = 0; par < codigo.pares; ++par) {
            const unsigned indice = codigo.indice(par);
            resultado.incluir(true, 10u * codigo.tempos[2 * indice]);
            resultado.incluir(false, 10u * codigo.tempos[2 * indice + 1]);
        }
        return resultado;
    }
}
}
