#pragma once
#include <cstdint>

namespace Cartao { namespace AcessoUsb {
    // Uso exclusivo pelo serviço MSC, com o FAT local desmontado.
    uint32_t abrir();
    void fechar();
    bool ler(uint32_t lba, uint8_t* dados, unsigned setores);
    bool gravar(uint32_t lba, const uint8_t* dados, unsigned setores);
    bool sincronizar();
}}
