#include "Infravermelho.h"
#include <Arduino.h>
#include <config/Firmware.h>
#include <driver/rmt.h>
#include <hal/rmt_ll.h>
#include <soc/rmt_reg.h>
#include <algorithm>

namespace Infravermelho {
    namespace {
        // O LED RGB de Energia usa o primeiro canal TX via neopixelWrite.
        constexpr auto canal = RMT_CHANNEL_3;
        constexpr auto pino = gpio_num_t(Firmware::pinoEmissorIR);
        constexpr auto interrupcoes = RMT_CH3_TX_END_INT_CLR | RMT_CH3_ERR_INT_CLR;
        // Os canais 4 a 7 só recebem e não são usados. A memória deles comporta os sinais longos.
        constexpr unsigned blocos = 5, itensTotal = blocos * RMT_MEM_ITEM_NUM;
        static_assert(Onda::limite == itensTotal * 2 - 1, "A onda deve caber na memória do canal");
        Emissor estado;
        uint32_t frequenciaAtual = 0;
        uint8_t cicloAtual = 0;
        bool configuracaoValida = false;

        esp_err_t configurar(uint32_t frequencia, uint8_t ciclo) {
            if (configuracaoValida && frequencia == frequenciaAtual && ciclo == cicloAtual) return ESP_OK;
            rmt_config_t config = RMT_DEFAULT_CONFIG_TX(pino, canal);
            config.mem_block_num = blocos;
            config.tx_config.carrier_en = frequencia != 0;
            config.tx_config.carrier_freq_hz = frequencia ? frequencia : 38000;
            config.tx_config.carrier_duty_percent = ciclo;
            auto resultado = rmt_config(&config);
            if (resultado == ESP_OK) resultado = rmt_set_tx_intr_en(canal, false);
            configuracaoValida = resultado == ESP_OK;
            frequenciaAtual = frequencia;
            cicloAtual = ciclo;
            return resultado;
        }

        void parar() {
            const auto resultado = rmt_tx_stop(canal);
            REG_WRITE(RMT_INT_CLR_REG, interrupcoes);
            if (resultado != ESP_OK) {
                gpio_reset_pin(pino);
                estado.falhaAoParar();
                Serial.printf("IR: falha ao parar RMT (%s)\n", esp_err_to_name(resultado));
            }
        }
    }

    void iniciar() {
        const auto resultado = configurar(38000, 33);
        estado.configurar(resultado == ESP_OK);
        if (!estado.disponivel) {
            gpio_reset_pin(pino);
            Serial.printf("IR: RMT indisponível (%s)\n", esp_err_to_name(resultado));
        }
    }

    const Emissor& emissor() { return estado; }

    bool transmitir(Codigo codigo) { return codigo.valido() && transmitir(criarOnda(codigo)); }

    bool transmitir(const Onda& onda) {
        if (!estado.pronto() || !onda.pronto()) return false;
        // Os itens que sobram ficam zerados e marcam o fim da transmissão.
        rmt_item32_t itens[itensTotal]{};
        const auto& pulsos = onda.pulsos;
        for (size_t i = 0; i < pulsos.size(); ++i)
            itens[i / 2].val |= uint32_t(pulsos[i]) << (i % 2 ? 16 : 0);
        auto resultado = configurar(onda.frequencia, onda.ciclo);
        if (resultado == ESP_OK) resultado = rmt_fill_tx_items(canal, itens, pulsos.size() / 2 + 1, 0);
        const uint32_t minimo = Emissor::timeoutMs, prazo = std::max(minimo, onda.duracaoMs() + 80);
        if (!estado.iniciar(millis(), resultado == ESP_OK, prazo)) return false;

        // O quadro já está na RAM do periférico. O loop consulta os bits brutos de
        // conclusão e erro, sem ISR ou semáforo pendente para liberar ao cancelar.
        REG_WRITE(RMT_INT_CLR_REG, interrupcoes);
        rmt_tx_memory_reset(canal);
        rmt_ll_tx_start(&RMT, canal);
        return true;
    }

    void atualizar() {
        if (estado.estado != Estado::Enviando) return;
        const auto bits = REG_READ(RMT_INT_RAW_REG);
        Sinal sinal = Sinal::Aguardando;
        if (bits & RMT_CH3_ERR_INT_RAW) sinal = Sinal::Erro;
        else if (bits & RMT_CH3_TX_END_INT_RAW) sinal = Sinal::Concluido;
        if (estado.atualizar(millis(), sinal)) parar();
    }

    void cancelar() {
        atualizar();
        if (estado.cancelar()) parar();
    }
}
