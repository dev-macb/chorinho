#include <config/Firmware.h>
#include <M5Cardputer.h>
#include "ui/telas/abertura/Abertura.h"
#include "app/Aplicacao.h"
#include "ui/Desempenho.h"
#include "services/conectividade/TecladoUsb.h"
#include "config/Preferencias.h"
#include "services/sistema/Ajustes.h"
#include "services/conectividade/Conectividade.h"
#include "services/sistema/Energia.h"
#include "services/conectividade/Infravermelho.h"

#ifdef CHORINHO_TESTE_LUA
// Folga para medir o uso real antes de escolher o tamanho definitivo.
SET_LOOP_TASK_STACK_SIZE(16 * 1024)
#endif

namespace {
    constexpr int rotacaoHorizontal = 0;
    uint32_t inicioAbertura = 0;
    bool emAbertura = true;
}

void setup() {
    auto configuracao = M5.config();
    M5Cardputer.begin(configuracao, true);
    auto& tela = M5Cardputer.Display;
    tela.setRotation(rotacaoHorizontal);

    Serial.begin(115200);
    TecladoUsb::iniciar();
    Config::iniciar();
    Ajustes::iniciar();
    Conectividade::iniciar();
    Infravermelho::iniciar();
    Serial.printf("Chorinho %s | %s\n", Firmware::versao, Firmware::placa);
    Serial.printf("Tela: %d x %d\n", tela.width(), tela.height());
    inicioAbertura = millis();
}

void loop() {
    M5Cardputer.update();

    if (emAbertura) {
        Energia::atualizarCarga();
        const uint32_t tempoDecorrido = millis() - inicioAbertura;
        if (Abertura::atualizar(tempoDecorrido)) {
            emAbertura = false;
            Aplicacao::iniciar();
        }
    } else {
        Aplicacao::atualizar();
    }

#ifdef CHORINHO_MEDIR_UI
    MetricasUI::atualizar();
#endif
    delay(!emAbertura && Aplicacao::ociosoComTelaApagada() ? 20 : 5);
}
