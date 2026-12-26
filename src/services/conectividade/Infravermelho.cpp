#include "Infravermelho.h"
#include <Arduino.h>
#include <config/Firmware.h>
#include <driver/rmt.h>
#include <hal/rmt_ll.h>
#include <soc/rmt_reg.h>

namespace Infravermelho {
    namespace {
        // O LED RGB de Energia usa o primeiro canal TX via neopixelWrite.
        constexpr auto canal = RMT_CHANNEL_3;
        constexpr auto pino = gpio_num_t(Firmware::pinoEmissorIR);
        constexpr auto interrupcoes = RMT_CH3_TX_END_INT_CLR | RMT_CH3_ERR_INT_CLR;
        Emissor estado;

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
        rmt_config_t config = RMT_DEFAULT_CONFIG_TX(pino, canal);
        config.tx_config.carrier_en = true;
        config.tx_config.carrier_duty_percent = 33;
        auto resultado = rmt_config(&config);
        if (resultado == ESP_OK) resultado = rmt_set_tx_intr_en(canal, false);
        estado.configurar(resultado == ESP_OK);
        if (!estado.disponivel) {
            gpio_reset_pin(pino);
            Serial.printf("IR: RMT indisponível (%s)\n", esp_err_to_name(resultado));
        }
    }

    const Emissor& emissor() { return estado; }

    bool transmitir(Codigo codigo) {
        if (!estado.pronto() || !codigo.valido()) return false;
        const auto quadro = codificarNec(codigo);
        static_assert(std::tuple_size<QuadroNec>::value < RMT_MEM_ITEM_NUM, "O quadro deve caber no canal");
        rmt_item32_t itens[std::tuple_size<QuadroNec>::value + 1]{};
        for (unsigned i = 0; i < quadro.size(); ++i) {
            itens[i].level0 = 1;
            itens[i].duration0 = quadro[i].marca;
            itens[i].duration1 = quadro[i].espaco;
        }
        const auto resultado = rmt_fill_tx_items(canal, itens, sizeof itens / sizeof *itens, 0);
        if (!estado.iniciar(millis(), resultado == ESP_OK)) return false;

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
