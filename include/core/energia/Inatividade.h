#pragma once
#include <stdint.h>

namespace Energia {
    struct Opcao { uint16_t segundos; const char* nome; };
    constexpr Opcao tempos[] = {
        {0, "Nunca"}, {15, "15 s"}, {30, "30 s"}, {60, "1 min"},
        {120, "2 min"}, {300, "5 min"}, {600, "10 min"}
    };
    constexpr unsigned quantidade = sizeof(tempos) / sizeof(tempos[0]);

    class Inatividade {
        uint32_t ultima = 0;
        unsigned salvo = 0;
        unsigned escolha = 0;
        bool apagada = false;
        bool aguardarSoltar = false;

    public:
        enum class Evento { Normal, Apagar, Acordar, Ignorar };

        void carregar(uint16_t segundos) {
            salvo = 0;
            for (unsigned i = 0; i < quantidade; ++i)
                if (tempos[i].segundos == segundos) salvo = i;
            cancelar();
        }
        void ajustar(bool direita) {
            escolha = (escolha + (direita ? 1 : quantidade - 1)) % quantidade;
        }
        const Opcao& valor() const { return tempos[escolha]; }
        bool alterado() const { return escolha != salvo; }
        void confirmar() { salvo = escolha; }
        void cancelar() { escolha = salvo; }

        bool telaApagada() const { return apagada; }

        Evento atualizar(uint32_t agora, bool tecla, bool manterAcesa = false) {
            if (!tecla) aguardarSoltar = false;
            if (tecla || manterAcesa) {
                ultima = agora;
                if (apagada) {
                    apagada = false;
                    aguardarSoltar = tecla;
                    return Evento::Acordar;
                }
                return aguardarSoltar ? Evento::Ignorar : Evento::Normal;
            }
            if (apagada) return Evento::Ignorar;
            const uint32_t limite = tempos[salvo].segundos * 1000UL;
            if (limite && agora - ultima >= limite) {
                apagada = true;
                return Evento::Apagar;
            }
            return Evento::Normal;
        }
    };
}
