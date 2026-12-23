#include "ui/Desempenho.h"
#include "Cachorro.h"
#include "ui/Tema.h"
#include <core/interface/SequenciaAbertura.h>
#include <M5Cardputer.h>
#include <cmath>
#include <initializer_list>

namespace {
    constexpr int lado = 48;
    constexpr uint32_t intervaloQuadro = 16;
    M5Canvas quadro;
    uint32_t proximoQuadro = 0;

    struct Ponto {
        float x, y;
    };

    void desenharCachorro(float angulo) {
        const float seno = sinf(angulo);
        const float cosseno = cosf(angulo);
        const float passada = 6 * sinf(3 * angulo);
        const float abano = 4 * sinf(2 * angulo);
        const float centro = (quadro.width() - 1) / 2.0f;

        // A grade é ampliada 2x na tela. A escala final é 84% da original.
        constexpr float escala = 0.42f;
        auto girar = [&](Ponto p) -> Ponto {
            return {roundf(centro + escala * (p.x * cosseno - p.y * seno)),
                    roundf(centro + escala * (p.x * seno + p.y * cosseno))};
        };

        auto contorno = [&](std::initializer_list<Ponto> pontos) {
            auto anterior = girar(*pontos.begin());
            for (auto it = pontos.begin() + 1; it != pontos.end(); ++it) {
                auto atual = girar(*it);
                quadro.drawLine(anterior.x, anterior.y, atual.x, atual.y, Tema::destaque);
                anterior = atual;
            }
        };

        // Costas arqueadas e barriga.
        contorno({{-33,-28}, {-25,-37}, {-14,-42}, {0,-44}, {14,-42},
                  {27,-36}, {37,-26}, {43,-14}, {44,-4}});
        contorno({{-13,-17}, {-3,-21}, {7,-21}, {17,-16}, {22,-10}});

        // Cabeça, focinho, orelha e olho.
        contorno({{-33,-28}, {-44,-25}, {-50,-18}, {-51,-8}, {-48,-2},
                  {-51,8}, {-45,13}, {-39,11}, {-35,3}, {-27,0}, {-22,-8}});
        contorno({{-39,-24}, {-31,-34}, {-20,-35 + abano}, {-18,-30 + abano},
                  {-25,-19}, {-32,-15}, {-37,-17}});
        contorno({{-50,6}, {-46,7}, {-45,12}});
        auto olho = girar({-41,-7});
        quadro.drawPixel(olho.x, olho.y, Tema::destaque);

        // Patas dianteiras e traseiras em fases opostas.
        contorno({{-23,-11}, {-20,1}, {-24 + passada,12}, {-21 + passada,16},
                  {-16 + passada,15}, {-10,2}, {-13,-17}});
        contorno({{22,-10}, {19,2}, {12 - passada,12}, {14 - passada,16},
                  {20 - passada,16}, {30,5}, {35,-5}});

        // A ponta do rabo acompanha o focinho sem encostar nele.
        contorno({{44,-4}, {46,9}, {42,23}, {33,35}, {20,43}, {5,47},
                  {-12,46}, {-27,40}, {-37,32}, {-41,24 + abano},
                  {-32,29 + abano}, {-20,34}, {-6,37}, {7,36}, {19,31},
                  {29,22}, {34,10}, {35,-5}});
    }
}

bool Cachorro::iniciar(bool limparTela) {
    quadro.setPsram(false);
    if (!quadro.createSprite(lado, lado)) {
        return false;
    }
    proximoQuadro = 0;
    if (limparTela) M5Cardputer.Display.fillScreen(Tema::fundo);
    return true;
}

void Cachorro::atualizar(uint32_t tempoCorrida, int centroY, float escala) {
    if (tempoCorrida < proximoQuadro) return;
    UI_PARCIAL();
    proximoQuadro = tempoCorrida + intervaloQuadro;

    const uint32_t tempoNaVolta = tempoCorrida % Abertura::tempoVolta;
    const float angulo = -TWO_PI * tempoNaVolta / Abertura::tempoVolta;
    quadro.fillScreen(Tema::fundo);
    desenharCachorro(angulo);

    auto& tela = M5Cardputer.Display;
    quadro.pushRotateZoom(&tela, tela.width() / 2, centroY < 0 ? tela.height() / 2 : centroY, 0, escala, escala);
}

void Cachorro::finalizar() {
    quadro.deleteSprite();
}
