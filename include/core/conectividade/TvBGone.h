#pragma once
#include "OndaIR.h"

namespace Infravermelho {
namespace TvBGone {
    enum class Regiao { Americas, Europa };
    unsigned total(Regiao regiao);
    Onda onda(Regiao regiao, unsigned posicao);

    struct Sequencia {
        enum class Fase { Inativa, Emitindo, Intervalo, Concluida, Cancelada, Falha };
        static constexpr uint32_t intervaloMs = 250;
        Fase fase = Fase::Inativa;
        unsigned enviados = 0;

        bool ativa() const { return fase == Fase::Emitindo || fase == Fase::Intervalo; }

        template<class Enviar>
        void iniciar(unsigned quantidade, Enviar enviar) {
            enviados = 0;
            totalCodigos = quantidade;
            fase = quantidade && enviar(0) ? Fase::Emitindo : Fase::Falha;
        }

        template<class Enviar>
        bool atualizar(uint32_t agora, Estado emissor, Enviar enviar) {
            if (fase == Fase::Emitindo) {
                if (emissor == Estado::Enviando) return false;
                if (emissor == Estado::Enviado) {
                    fimDoEnvio = agora;
                    fase = ++enviados == totalCodigos ? Fase::Concluida : Fase::Intervalo;
                } else {
                    fase = emissor == Estado::Cancelado ? Fase::Cancelada : Fase::Falha;
                }
                return true;
            }
            if (fase != Fase::Intervalo || agora - fimDoEnvio < intervaloMs) return false;
            fase = enviar(enviados) ? Fase::Emitindo : Fase::Falha;
            return fase == Fase::Falha;
        }

        bool cancelar() {
            if (!ativa()) return false;
            fase = Fase::Cancelada;
            return true;
        }

    private:
        uint32_t fimDoEnvio = 0;
        unsigned totalCodigos = 0;
    };
}
}
