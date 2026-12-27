#include "QuadroApp.h"
#include "ui/Tema.h"
#include "ui/Layout.h"
#include <M5Cardputer.h>

namespace QuadroApp {
    using Forma = Apps::ApiLua::Forma;
    static M5Canvas quadro;
    static constexpr uint16_t paleta[] = {
        Tema::fundo, Tema::texto, Tema::secundario, Tema::destaque, Tema::titulo, Tema::ativo, Tema::perigo,
        0x0000, 0xffff, 0xf800, 0x07e0, 0x001f, 0xf81f, 0xffe0, 0x07ff, Tema::paisagem
    };
    static_assert(Apps::larguraQuadro == Layout::largura && Apps::alturaQuadro == Layout::altura - Layout::conteudo,
                  "A área do app deve respeitar o cabeçalho");

    bool criar() {
        quadro.setPsram(false);
        quadro.setColorDepth(4);
        if (!quadro.createSprite(Apps::larguraQuadro, Apps::alturaQuadro)) return false;
        if (!quadro.createPalette(paleta, sizeof paleta / sizeof *paleta)) {
            liberar();
            return false;
        }
        quadro.setFont(&fonts::efontJA_12_b);
        quadro.setTextWrap(false, false);
        quadro.fillScreen(uint8_t(0));
        return true;
    }

    void liberar() { quadro.deleteSprite(); quadro.deletePalette(); }
    void apresentar() { quadro.pushSprite(&M5Cardputer.Display, 0, Layout::conteudo); }

    static unsigned distancia(uint16_t a, uint16_t b) {
        const int r = int(a >> 11) - int(b >> 11);
        const int g = int((a >> 5) & 63) - int((b >> 5) & 63);
        const int azul = int(a & 31) - int(b & 31);
        return 4 * r * r + g * g + 4 * azul * azul;
    }

    static uint8_t indice(uint16_t cor) {
        uint8_t melhor = 0;
        unsigned minimo = distancia(cor, paleta[0]);
        for (uint8_t i = 1; minimo && i < sizeof paleta / sizeof *paleta; ++i) {
            const unsigned atual = distancia(cor, paleta[i]);
            if (atual < minimo) { minimo = atual; melhor = i; }
        }
        return melhor;
    }

    int larguraTexto(const char* texto, int tamanho) {
        quadro.setTextSize(tamanho);
        return quadro.textWidth(texto);
    }

    void desenhar(const Apps::ApiLua::Desenho& d) {
        const uint8_t tinta = indice(d.cor);
        switch (d.forma) {
            case Forma::Limpar: quadro.fillScreen(tinta); break;
            case Forma::Texto:
                quadro.setTextSize(d.a);
                quadro.setTextColor(tinta);
                quadro.drawString(d.texto, d.x, d.y);
                break;
            case Forma::Linha: quadro.drawLine(d.x, d.y, d.a, d.b, tinta); break;
            case Forma::Retangulo:
                if (!d.c && d.cheio) quadro.fillRect(d.x, d.y, d.a, d.b, tinta);
                else if (!d.c) quadro.drawRect(d.x, d.y, d.a, d.b, tinta);
                else if (d.cheio) quadro.fillRoundRect(d.x, d.y, d.a, d.b, d.c, tinta);
                else quadro.drawRoundRect(d.x, d.y, d.a, d.b, d.c, tinta);
                break;
            case Forma::Circulo:
                if (d.cheio) quadro.fillCircle(d.x, d.y, d.a, tinta);
                else quadro.drawCircle(d.x, d.y, d.a, tinta);
                break;
            case Forma::Triangulo:
                if (d.cheio) quadro.fillTriangle(d.x, d.y, d.a, d.b, d.c, d.d, tinta);
                else quadro.drawTriangle(d.x, d.y, d.a, d.b, d.c, d.d, tinta);
                break;
        }
    }
}
