#include "Energia.h"
#include "services/sistema/Entrada.h"
#include <M5Cardputer.h>
#include <esp32-hal-rgb-led.h>
#include <tusb.h>
#include "config/Preferencias.h"

namespace Energia {
    Inatividade tempo;

    static Bateria bateria;
    static MedicaoBateria medicao;
    static Tendencia tendencia;
    static UsbAtivo usb;
    static NivelEmDescarga nivel;
    constexpr uint32_t intervaloAmostraMs = 1000;
    constexpr uint32_t estabilizacaoConsumoMs = 10000;

    const char* estadoCarga(Carga carga) {
        switch (carga) {
            case Carga::Estimada: return "Indício de carga";
            case Carga::Confirmada: return "Carregando";
            default: return "Sem indicação de carga";
        }
    }

    // No ESP-IDF 4 o backend RMT do M5Unified não implementa a escrita do LED.
    constexpr uint8_t pinoRGB = 21;
    static bool simulando;
    static bool transmitindoIR;

    static int brilhoEfetivo(int brilhoConfigurado) {
        // O GPIO38 alimenta a iluminação e o RGB. O LED exige alimentação contínua.
        if (bateria.alimentacaoDetectada()) return 255;
        return tempo.telaApagada() ? 0 : brilhoConfigurado;
    }

    static void atualizarLed(bool forcar = false) {
        enum class Cor { Apagado, Verde, Vermelho, Azul };
        static uint32_t envio = 0;
        static Cor anterior = Cor::Apagado;
        const uint32_t agora = millis();
        const Cor cor = bateria.alimentacaoDetectada() ? Cor::Verde :
                        transmitindoIR ? Cor::Azul : simulando ? Cor::Vermelho : Cor::Apagado;
        auto& tela = M5Cardputer.Display;
        const int configurado = tela.getBrightness();
        const int efetivo = brilhoEfetivo(configurado);
        static int ultimoConfigurado = -1;
        static int ultimoEfetivo = -1;
        if (forcar || configurado != ultimoConfigurado || efetivo != ultimoEfetivo) {
            // O painel recebe o brilho temporário sem sobrescrever o ajuste do usuário.
            tela.getPanel()->setBrightness(efetivo);
            ultimoConfigurado = configurado;
            ultimoEfetivo = efetivo;
        }
        if (!efetivo) return;
        if (!forcar && anterior == cor && (cor == Cor::Apagado || agora - envio < 250)) return;
        neopixelWrite(pinoRGB, cor == Cor::Vermelho ? 64 : 0,
                      cor == Cor::Verde ? 64 : 0, cor == Cor::Azul ? 64 : 0);
        envio = agora;
        anterior = cor;
    }

    void indicarSimulacao(bool ativa) {
        if (simulando == ativa) return;
        simulando = ativa;
        atualizarLed(true);
    }

    void indicarTransmissaoIR(bool ativa) {
        if (transmitindoIR == ativa) return;
        transmitindoIR = ativa;
        atualizarLed(true);
    }

    bool atualizarCarga(uint8_t atividades) {
        static uint32_t ultima;
        static bool amostrou = false;
        static uint8_t atividadesAnteriores;
        static int brilhoAnterior = -1;
        static uint32_t ultimaTransicao;
        const uint32_t agora = millis();
        const auto anterior = bateria;
        bateria.usbAtivo = usb.atualizar(agora, tud_mounted());
        const int brilho = brilhoEfetivo(M5Cardputer.Display.getBrightness());
        const bool mudouUsb = anterior.usbAtivo != bateria.usbAtivo;
        if (brilho != brilhoAnterior || atividades != atividadesAnteriores || mudouUsb) {
            brilhoAnterior = brilho;
            atividadesAnteriores = atividades;
            ultimaTransicao = agora;
            if (mudouUsb) {
                tendencia = {};
                if (bateria.carga == Carga::Estimada) bateria.carga = Carga::SemIndicacao;
            } else {
                tendencia.reancorar();
            }
        }
        const bool amostrar = !amostrou || agora - ultima >= intervaloAmostraMs;
        const bool estavel = agora - ultimaTransicao >= estabilizacaoConsumoMs;
        if (amostrar) {
            amostrou = true;
            ultima = agora;
            const int mv = M5Cardputer.Power.getBatteryVoltage();
            medicao.amostrar(mv);
            bateria.mv = medicao.tensao();
            const auto estado = M5Cardputer.Power.getChargeState();
            if (estado == m5::charge_state_t::unsupported || estado == m5::charge_state_t::undetermined) {
                bateria.carga = tendencia.medir(tensaoValida(mv) ? bateria.mv : mv, estavel)
                                ? Carga::Estimada : Carga::SemIndicacao;
            } else {
                tendencia = {};
                bateria.carga = m5::charge_states_any_charging.contains(estado)
                                ? Carga::Confirmada : Carga::SemIndicacao;
            }
        }
        bateria.nivel = nivel.atualizar(agora, bateria.mv, bateria.alimentacaoDetectada());
        bateria.estabilizando = nivel.estabilizando();
        const bool mudouEstado = anterior.carga != bateria.carga || anterior.usbAtivo != bateria.usbAtivo;
        if (mudouEstado)
            Serial.printf("Energia: %s, USB %s\n", estadoCarga(bateria.carga), bateria.usbAtivo ? "ativo" : "sem dados");
        atualizarLed();
        return mudouEstado || anterior.valida() != bateria.valida() ||
               anterior.estabilizando != bateria.estabilizando;
    }

    Bateria lerBateria() { return bateria; }

    void iniciar() {
        tempo.carregar(Config::atual().inatividade);
        tempo.atualizar(millis(), true);
    }

    Inatividade::Evento atualizarTela(bool atividadeG0, bool manterAcesa) {
        using Evento = Inatividade::Evento;
        const bool tecla = atividadeG0 || Entrada::quantidade() != 0;
        const auto evento = tempo.atualizar(millis(), tecla, manterAcesa);
        auto& tela = M5Cardputer.Display;
        if (evento == Evento::Apagar) {
            tela.waitDisplay();
            tela.sleep();
            atualizarLed(true);
        } else if (evento == Evento::Acordar) {
            tela.wakeup();
            atualizarLed(true);
        }
        return evento;
    }
}
