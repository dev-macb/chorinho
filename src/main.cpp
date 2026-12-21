#include <M5Cardputer.h>

namespace {
    constexpr char versao[] = "0.1.1-dev";
    constexpr int rotacaoHorizontal = 0;
    constexpr int margem = 10;
    constexpr int linhaContador = 100;
    constexpr int alturaContador = 20;

    constexpr uint16_t corFundo = 0x0882;
    constexpr uint16_t corTexto = 0xE77E;
    constexpr uint16_t corDestaque = 0x3DFF;

    unsigned long totalEventos = 0;

    void desenharTelaInicial() {
        auto& tela = M5Cardputer.Display;
        tela.setRotation(rotacaoHorizontal);
        tela.fillScreen(corFundo);
        Serial.printf("Tela: %d x %d\n", tela.width(), tela.height());

        tela.setTextColor(corDestaque, corFundo);
        tela.setTextSize(2);
        tela.drawString("CHORINHO", margem, 12);
        tela.drawFastHLine(margem, 40, tela.width() - 2 * margem, corDestaque);

        tela.setTextColor(corTexto, corFundo);
        tela.setTextSize(1);
        tela.setCursor(margem, 54);
        tela.printf("Alvo v1.1  /  %s", versao);
        tela.drawString("Pressione uma tecla", margem, 77);
    }

    void desenharContador() {
        auto& tela = M5Cardputer.Display;
        const int largura = tela.width() - margem;
        tela.fillRect(margem, linhaContador, largura, alturaContador, corFundo);
        tela.setTextColor(corTexto, corFundo);
        tela.setTextSize(2);
        tela.setCursor(margem, linhaContador);
        tela.printf("Eventos: %lu", totalEventos);
    }

    void processarTeclado() {
        auto& teclado = M5Cardputer.Keyboard;
        if (!teclado.isChange() || !teclado.isPressed()) {
            return;
        }

        ++totalEventos;
        desenharContador();
        Serial.printf("Eventos: %lu\n", totalEventos);
    }
}

void setup() {
    auto configuracao = M5.config();
    M5Cardputer.begin(configuracao, true);

    Serial.begin(115200);
    Serial.printf("Chorinho %s | v1.1\n", versao);

    desenharTelaInicial();
    desenharContador();
}

void loop() {
    M5Cardputer.update();
    processarTeclado();
    delay(5);
}
