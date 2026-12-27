#include "Desempenho.h"
#ifdef CHORINHO_MEDIR_UI
#include <core/interface/MetricasUI.h>
#include <Arduino.h>

namespace MetricasUI {
    static Coletor coletor;
    static uint32_t ultimaAmostra;

    struct Relatorio {
        Janela janela;
        uint32_t periodo, id;
    };
    constexpr unsigned capacidade = 4;
    static Relatorio fila[capacidade];
    static unsigned primeiro, pendentes, parte;
    static uint32_t sequencia, descartados;

    static void amostrar(uint32_t agora) {
        coletor.janela.amostrar(ESP.getHeapSize(), ESP.getFreeHeap());
        ultimaAmostra = agora;
    }

    static void fechar(const Janela& janela, uint32_t periodo) {
        ++sequencia;
        if (pendentes == capacidade) {
            ++descartados;
            return;
        }
        fila[(primeiro + pendentes) % capacidade] = {janela, periodo, sequencia};
        ++pendentes;
    }

    Medicao::Medicao(bool completa) { coletor.iniciar(micros(), completa); }
    Medicao::~Medicao() {
        const auto agora = micros();
        coletor.terminar(agora, fechar);
        if (coletor.janela.tela && coletor.janela.minimo == UINT32_MAX) amostrar(agora);
    }

    void identificar(const char* nome) { coletor.identificar(nome); }

    // O CDC do Cardputer tem 64 bytes de TX. Cada parte cabe em uma única escrita.
    static void enviar() {
        if (!pendentes) return;
        const int disponivel = Serial.availableForWrite();
        if (disponivel <= 0) return;
        const auto& r = fila[primeiro];
        const auto& j = r.janela;
        char linha[65];
        int n;
        if (parte == 0)
            n = snprintf(linha, sizeof linha, "UI,%u,%s,%u,%u,%u\n",
                         r.id, j.tela, r.periodo, j.completas, j.parciais);
        else if (parte == 1)
            n = snprintf(linha, sizeof linha, "UI_T,%u,%u,%u,%u,%u,%u\n",
                         r.id, j.total, j.media(), j.pico, j.hz100(r.periodo), j.percentual100(r.periodo));
        else
            n = snprintf(linha, sizeof linha, "UI_H,%u,%u,%u,%u,%u\n",
                         r.id, j.usado, j.livre, j.minimo, descartados);

        if (n <= 0 || n >= int(sizeof linha)) {
            ++descartados;
        } else {
            if (disponivel < n) return;
            if (Serial.write(reinterpret_cast<const uint8_t*>(linha), n) != size_t(n)) return;
            if (++parte < 3) return;
        }
        parte = 0;
        primeiro = (primeiro + 1) % capacidade;
        --pendentes;
    }

    void atualizar() {
        const uint32_t agora = micros();
        if (agora - ultimaAmostra >= 250000u) amostrar(agora);
        coletor.atualizar(agora, fechar);
        if (coletor.janela.minimo == UINT32_MAX) amostrar(agora);
        enviar();
    }
}
#endif
