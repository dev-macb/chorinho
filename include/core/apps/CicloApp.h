#pragma once
#include <cstdint>

namespace Apps {
    // Teclas e tempo de um app aberto. Recebe o instante e o mapa de teclas, sem acessar hardware.
    class CicloApp {
        uint64_t anteriores = 0, bloqueadas = 0;
        uint32_t acumulado = 0, inicio = 0, ultimaAtualizacao = 0;
        bool pausado = false;

        // Uma tecla já pressionada pertence ao sistema até ser solta.
        void sincronizar(uint64_t teclas) { anteriores = bloqueadas = teclas; }

    public:
        static constexpr uint32_t intervaloMs = 34, dtMaximoMs = 100;

        void abrir(uint32_t agora, uint64_t teclas) {
            acumulado = 0;
            inicio = ultimaAtualizacao = agora;
            pausado = false;
            sincronizar(teclas);
        }

        // O tempo gasto na abertura não entra no primeiro dt.
        void concluirAbertura(uint32_t agora) { ultimaAtualizacao = agora; }

        bool suspenso() const { return pausado; }
        uint32_t tempo(uint32_t agora) const { return acumulado + (pausado ? 0 : agora - inicio); }

        void suspender(uint32_t agora, uint64_t teclas) {
            acumulado = tempo(agora);
            pausado = true;
            sincronizar(teclas);
        }

        void retomar(uint32_t agora, uint64_t teclas) {
            pausado = false;
            inicio = ultimaAtualizacao = agora;
            sincronizar(teclas);
        }

        // Devolve as teclas que passaram de soltas para pressionadas.
        uint64_t lerTeclas(uint64_t teclas) {
            const uint64_t novas = teclas & ~anteriores;
            anteriores = teclas;
            bloqueadas &= teclas;
            return novas;
        }

        bool bloqueada(uint64_t mascara) const { return (mascara & bloqueadas) != 0; }

        // Devolve o dt da próxima atualização, ou 0 se ainda não é hora.
        uint32_t avancar(uint32_t agora) {
            const uint32_t dt = agora - ultimaAtualizacao;
            if (dt < intervaloMs) return 0;
            ultimaAtualizacao = agora;
            if (dt > dtMaximoMs) return dtMaximoMs;
            return dt;
        }
    };
}
