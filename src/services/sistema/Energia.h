#pragma once
#include <core/energia/Carga.h>
#include <core/energia/Inatividade.h>

namespace Energia {
    enum class Atividade : uint8_t {
        Audio = 1 << 0, Microfone = 1 << 1, Cartao = 1 << 2, Wifi = 1 << 3,
        Ble = 1 << 4, Infravermelho = 1 << 5, Aviso = 1 << 6
    };

    Bateria lerBateria();
    // Indica mudança de estado para atualização imediata da interface.
    bool atualizarCarga(uint8_t atividades = 0);
    void indicarSimulacao(bool ativa);
    void indicarTransmissaoIR(bool ativa);
    const char* estadoCarga(Carga carga);
    extern Inatividade tempo;
    void iniciar();
    Inatividade::Evento atualizarTela(bool atividadeG0, bool manterAcesa);
}
