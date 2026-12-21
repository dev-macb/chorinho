#include <M5Cardputer.h>
#include "Abertura.h"
#include "Contador.h"
#include "Tema.h"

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
    Serial.printf("Chorinho %s | v1.1\n", Tema::versao);
    Serial.printf("Tela: %d x %d\n", tela.width(), tela.height());
    inicioAbertura = millis();
}

void loop() {
    M5Cardputer.update();

    if (emAbertura) {
        const uint32_t tempoDecorrido = millis() - inicioAbertura;
        if (Abertura::atualizar(tempoDecorrido)) {
            emAbertura = false;
            Contador::iniciar();
        }
    } else {
        Contador::atualizar();
    }

    delay(5);
}
