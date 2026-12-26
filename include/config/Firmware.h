#pragma once

#define CHORINHO_TEXTO_LITERAL(valor) #valor
#define CHORINHO_TEXTO(valor) CHORINHO_TEXTO_LITERAL(valor)

namespace Firmware {
    constexpr char placa[] = "Cardputer v1.1";
#ifdef CHORINHO_VERSAO
    constexpr char versao[] = CHORINHO_TEXTO(CHORINHO_VERSAO);
#else
    constexpr char versao[] = "0.2.0-dev";
#endif
    constexpr int pinoEmissorIR = 44;
}

#undef CHORINHO_TEXTO
#undef CHORINHO_TEXTO_LITERAL
