#include "Energia.h"
#include <core/Carga.h>
#include <M5Cardputer.h>
#include <esp32-hal-rgb-led.h>
#include <HWCDC.h>
#include "config/Preferencias.h"

namespace Energia {
    Inatividade tempo;
    static uint8_t brilhoAnterior;

    enum class Fonte { Nenhuma, Usb, Estimada, Confirmada };
    static Fonte fonte = Fonte::Nenhuma;
    static Tendencia tendencia;
    static UsbAtivo usb;

    bool indicadorVerde() { return fonte != Fonte::Nenhuma; }

    const char* estadoCarga() {
        switch (fonte) {
            case Fonte::Usb: return "USB ativo";
            case Fonte::Estimada: return "Carga estimada";
            case Fonte::Confirmada: return "Carregando";
            default: return "";
        }
    }

    // No ESP-IDF 4 o backend RMT do M5Unified não implementa a escrita do LED.
    constexpr uint8_t pinoRGB = 21;
    static uint32_t inicioTeste;
    static bool teste = false;
    static bool simulando;
    static CorLed corTeste = CorLed::Verde;

    bool testandoLed() { return teste; }
    bool testandoAzul() { return teste && corTeste == CorLed::Azul; }

    static void atualizarLed(bool forcar = false) {
        static uint32_t envio = 0;
        static uint8_t anterior = 0;
        const uint32_t agora = millis();
        if (teste && agora - inicioTeste >= 3000) teste = false;
        const bool azul = !simulando && testandoAzul();
        const bool verde = !simulando && !azul && (teste || indicadorVerde());
        const uint8_t cor = simulando ? 3 : azul ? 2 : verde ? 1 : 0;
        // O LED da v1.1 compartilha a alimentação da iluminação da tela.
        if (!M5Cardputer.Display.getBrightness()) return;
        if (!forcar && anterior == cor && (!cor || agora - envio < 250)) return;
        neopixelWrite(pinoRGB, simulando ? 64 : 0, verde ? 64 : 0, azul ? 64 : 0);
        envio = agora;
        anterior = cor;
    }

    void indicarSimulacao(bool ativa) {
        if (simulando == ativa) return;
        simulando = ativa;
        atualizarLed(true);
    }

    void testarLed(CorLed cor) {
        corTeste = cor;
        inicioTeste = millis();
        teste = true;
        atualizarLed(true);
    }

    void atualizarCarga() {
        static uint32_t ultima = 0;
        const uint32_t agora = millis();
        // isPlugged observa quadros USB mesmo sem um monitor serial aberto.
        const bool conectado = usb.atualizar(agora, HWCDC::isPlugged());
        static bool usbAnterior = false;
        const bool mudouUsb = conectado != usbAnterior;
        usbAnterior = conectado;
        if (mudouUsb || agora - ultima >= 1000) {
            ultima = agora;
            const auto estado = M5Cardputer.Power.getChargeState();
            Fonte nova = Fonte::Nenhuma;
            if (estado == m5::charge_state_t::unsupported ||
                estado == m5::charge_state_t::undetermined) {
                if (conectado) {
                    tendencia = Tendencia{};
                    nova = Fonte::Usb;
                } else if (tendencia.medir(M5Cardputer.Power.getBatteryVoltage())) {
                    nova = Fonte::Estimada;
                }
            } else if (m5::charge_states_any_charging.contains(estado)) {
                nova = Fonte::Confirmada;
            }
            if (nova != fonte) {
                fonte = nova;
                Serial.printf("Energia: %s, LED %s\n", indicadorVerde() ? estadoCarga() : "sem indicacao",
                              indicadorVerde() ? "verde" : "apagado");
            }
        }
        atualizarLed();
    }

    Bateria lerBateria() {
        // O driver limita o percentual mesmo quando o ADC retorna zero.
        const int mv = M5Cardputer.Power.getBatteryVoltage();
        return {mv, mv >= 2600 && mv <= 4400 ? M5Cardputer.Power.getBatteryLevel() : -1};
    }

    void iniciar() {
        atualizarLed(true);
        tempo.carregar(Config::atual().inatividade);
        tempo.atualizar(millis(), true);
    }

    bool salvar() {
        if (!tempo.alterado()) return true;
        auto novo = Config::atual();
        novo.inatividade = tempo.valor().segundos;
        const bool ok = Config::salvar(novo);
        if (ok) tempo.confirmar();
        return ok;
    }

    bool permitirEntrada(bool atividadeG0) {
        auto& tela = M5Cardputer.Display;
        using Evento = Inatividade::Evento;
        switch (tempo.atualizar(millis(), atividadeG0 || M5Cardputer.Keyboard.isPressed() != 0)) {
            case Evento::Apagar:
                brilhoAnterior = tela.getBrightness();
                tela.setBrightness(0);
                return false;
            case Evento::Acordar:
                tela.setBrightness(brilhoAnterior);
                atualizarLed(true);
                return false;
            case Evento::Ignorar: return false;
            case Evento::Normal: return true;
        }
        return false;
    }
}
