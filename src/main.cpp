#include <config/Firmware.h>
#include <M5Cardputer.h>
#include "ui/abertura/Abertura.h"
#include "ui/menu/Menu.h"
#include "ui/Desempenho.h"
#include "services/TecladoUsb.h"
#include "config/Preferencias.h"
#include "services/Ajustes.h"
#include "services/Energia.h"
#include "services/Conectividade.h"
#include "services/Infravermelho.h"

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
            Menu::iniciar();
        }
    } else {
        Menu::atualizar();
    }

#ifdef CHORINHO_MEDIR_UI
    MetricasUI::atualizar();
#endif
    delay(!emAbertura && Menu::ociosoComTelaApagada() ? 20 : 5);
}
