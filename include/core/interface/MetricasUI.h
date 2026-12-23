#pragma once
#include <stdint.h>
#include <string.h>

namespace MetricasUI {
    struct Janela {
        const char* tela = nullptr;
        uint32_t inicio = 0, completas = 0, parciais = 0;
        uint32_t total = 0, pico = 0;
        uint32_t livre = 0, minimo = UINT32_MAX, usado = 0;

        void amostrar(uint32_t heap, uint32_t disponivel) {
            livre = disponivel;
            const uint32_t consumo = heap >= livre ? heap - livre : 0;
            if (consumo > usado) usado = consumo;
            if (livre < minimo) minimo = livre;
        }

        void registrar(uint32_t duracao, bool completa) {
            if (completa) ++completas;
            else ++parciais;
            total += duracao;
            if (duracao > pico) pico = duracao;
        }

        uint32_t quantidade() const { return completas + parciais; }
        uint32_t media() const { return quantidade() ? total / quantidade() : 0; }
        uint32_t hz100(uint32_t periodo) const {
            return periodo ? uint64_t(quantidade()) * 100000000 / periodo : 0;
        }
        uint32_t percentual100(uint32_t periodo) const {
            return periodo ? uint64_t(total) * 10000 / periodo : 0;
        }
    };

    // Somente o loop da interface usa o coletor. Os nomes têm duração estática.
    class Coletor {
        unsigned profundidade = 0;
        uint32_t inicio = 0;
        bool completa = false;
        const char* destino = nullptr;

    public:
        Janela janela;

        void iniciar(uint32_t agora, bool integral) {
            if (profundidade++ == 0) {
                inicio = agora;
                completa = integral;
                destino = nullptr;
            }
        }

        void identificar(const char* nome) { destino = nome; }

        template<class Fechar>
        void terminar(uint32_t agora, Fechar fechar) {
            if (!profundidade || --profundidade) return;
            if (destino && (!janela.tela || strcmp(janela.tela, destino))) {
                if (janela.tela) fechar(janela, inicio - janela.inicio);
                janela = Janela{};
                janela.tela = destino;
                janela.inicio = inicio;
            }
            if (janela.tela) janela.registrar(agora - inicio, completa);
        }

        template<class Fechar>
        void atualizar(uint32_t agora, Fechar fechar) {
            if (!janela.tela || profundidade || agora - janela.inicio < 5000000u) return;
            fechar(janela, agora - janela.inicio);
            const auto nome = janela.tela;
            janela = Janela{};
            janela.tela = nome;
            janela.inicio = agora;
        }
    };
}
