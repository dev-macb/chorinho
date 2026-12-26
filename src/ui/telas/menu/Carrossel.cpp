#include "ui/Desempenho.h"
#include "Carrossel.h"
#include "IconesCategorias.h"
#include "ui/componentes/Texto.h"
#include <core/interface/Carrossel.h>

namespace Menu {
    static Carrossel carrossel;
    static QuadroIcone quadro;

    constexpr int centroIcones = 57;
    // Metade da área do ícone selecionado; as setas começam logo depois dela.
    constexpr int metadeSelecao = 35, distanciaSetas = 41;
    static_assert(metadeSelecao < distanciaSetas - 5, "O ícone animado apagaria as setas");

    static float proximidade(int casa) {
        const float distancia = fabsf(casa - carrossel.atual());
        return distancia < 1 ? 1 - distancia : 0;
    }

    // Envia as colunas do quadro que ficam a até `metade` pontos do centro e dentro da tela.
    static void desenharIconeCategoria(int casa, int centro, int metade) {
        const int esquerda = centro - QuadroIcone::largura / 2;
        int inicio = QuadroIcone::largura / 2 - metade, fim = QuadroIcone::largura / 2 + metade;
        if (esquerda + inicio < 0) inicio = -esquerda;
        if (esquerda + fim > Layout::largura) fim = Layout::largura - esquerda;
        if (inicio >= fim) return;

        const size_t categoria = Carrossel::indice(casa);
        const float perto = proximidade(casa);
        desenharCategoria(quadro, categoria, carrossel.tempo(categoria), perto);
        const uint16_t cores[] = {Tema::fundo, misturar(Tema::secundario, Tema::destaque, perto),
                                  misturar(Tema::secundario, Tema::paisagem, perto)};
        static lgfx::rgb565_t linha[QuadroIcone::largura];
        for (int y = 0; y < QuadroIcone::altura; ++y) {
            for (int x = inicio; x < fim; ++x) linha[x - inicio] = lgfx::rgb565_t(cores[int(quadro.em(x, y))]);
            M5Cardputer.Display.pushImage(esquerda + inicio, centroIcones - QuadroIcone::altura / 2 + y,
                                          fim - inicio, 1, linha);
        }
    }

    // O marcador da seleção estica e encolhe junto com a transição.
    static void desenharPaginacao() {
        auto& tela = M5Cardputer.Display;
        constexpr int passo = 14, altura = 5;
        const int topo = tela.height() - Layout::margem - altura / 2;
        static lgfx::rgb565_t pontos[passo * altura];
        const int primeira = int(floorf(carrossel.atual())) - 1;
        for (size_t i = 0; i < quantidade; ++i) {
            float perto = 0;
            for (int casa = primeira; casa < primeira + 4; ++casa)
                if (Carrossel::indice(casa) == i) perto = fmaxf(perto, proximidade(casa));
            const int metade = 2 + int(lroundf(3 * perto));
            const auto cor = lgfx::rgb565_t(misturar(Tema::secundario, Tema::destaque, perto));
            for (int y = 0; y < altura; ++y) {
                const int alcance = y == 0 || y == altura - 1 ? metade - 1 : metade;
                for (int x = 0; x < passo; ++x)
                    pontos[y * passo + x] = abs(x - passo / 2) <= alcance ? cor : lgfx::rgb565_t(uint16_t(Tema::fundo));
            }
            const int centro = Layout::centro + (int(i) - int(quantidade / 2)) * passo;
            tela.pushImage(centro - passo / 2, topo, passo, altura, pontos);
        }
    }

    // Os ícones ocupam colunas vizinhas da largura do quadro. Juntas, elas cobrem a faixa
    // inteira, por isso não é preciso apagar o quadro anterior.
    static void desenharFaixa() {
        constexpr int metade = QuadroIcone::largura / 2;
        const int desvio = lroundf(carrossel.atual() * QuadroIcone::largura);
        const int meio = lroundf(carrossel.atual());
        for (int casa = meio - 2; casa <= meio + 2; ++casa)
            desenharIconeCategoria(casa, Layout::centro + casa * QuadroIcone::largura - desvio, metade);
        desenharPaginacao();
        if (carrossel.emTransicao()) return;
        auto& tela = M5Cardputer.Display;
        for (int lado : {-1, 1}) {
            const int x = Layout::centro + lado * distanciaSetas;
            tela.drawLine(x, centroIcones, x - lado * 5, centroIcones - 5, Tema::destaque);
            tela.drawLine(x, centroIcones, x - lado * 5, centroIcones + 5, Tema::destaque);
        }
    }

    static void escreverNomes(const Estado& estado) {
        escrever(nomes[estado.anterior()], 34, 94, 64, Tema::secundario);
        escrever(nomes[estado.categoria()], Layout::centro, 92, 100, Tema::titulo, Layout::Fonte::titulo);
        escrever(nomes[estado.proxima()], Layout::largura - 34, 94, 64, Tema::secundario);
    }

    void desenharPrincipal(const Estado& estado) {
        carrossel.fixar(estado.categoria(), millis());
        desenharFaixa();
        escreverNomes(estado);
    }

    void navegarPrincipal(const Estado& estado) {
        UI_PARCIAL();
        carrossel.navegar(estado.categoria(), millis());
        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        limparFaixa(91, 30);
        escreverNomes(estado);
        tela.endWrite();
    }

    void animarPrincipal() {
        const auto parte = carrossel.atualizar(millis());
        if (parte == Carrossel::Quadro::Nenhum) return;
        UI_PARCIAL();
        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        if (parte == Carrossel::Quadro::Faixa) desenharFaixa();
        else desenharIconeCategoria(int(lroundf(carrossel.atual())), Layout::centro, metadeSelecao);
        tela.endWrite();
    }
}
