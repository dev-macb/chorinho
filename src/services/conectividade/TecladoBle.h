#pragma once
#include <cstdint>
#include <core/teclado/Teclado.h>

namespace TecladoBle {
    enum class Estado {
        Anunciando, Pareando, DigitarCodigo, MostrarCodigo, CompararCodigo, Preparando, Pronto, FalhaPareamento
    };
    bool abrir();
    void fechar();
    bool suspender();
    bool retomar();
    Estado estado();
    uint32_t codigoVisivel();
    void enviarCodigo(uint32_t codigo);
    void confirmarCodigo(bool aceito);
    bool atualizarTeclas(const TecladoHid::Relatorio& estado);
}
