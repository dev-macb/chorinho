#pragma once

#include <unity.h>
#include <core/interface/Carrossel.h>
#include "../../src/ui/telas/menu/IconesCategorias.h"

using Quadro = Menu::Carrossel::Quadro;

// Avança de ms em ms até o carrossel parar e devolve quantos quadros foram desenhados.
static unsigned concluirTransicao(Menu::Carrossel& carrossel, uint32_t& agora) {
    unsigned quadros = 0;
    for (int i = 0; i < 1000 && carrossel.emTransicao(); ++i)
        if (carrossel.atualizar(++agora) == Quadro::Faixa) ++quadros;
    TEST_ASSERT_FALSE(carrossel.emTransicao());
    return quadros;
}

static void teste_transicao_do_carrossel() {
    Menu::Carrossel carrossel;
    uint32_t agora = UINT32_MAX - 100; // Atravessa a volta do contador.
    carrossel.fixar(0, agora);
    carrossel.navegar(1, agora);
    float anterior = carrossel.atual();
    const uint32_t inicio = agora;
    while (carrossel.emTransicao() && agora - inicio < 1000) {
        if (carrossel.atualizar(++agora) == Quadro::Nenhum) continue;
        TEST_ASSERT_TRUE(carrossel.atual() > anterior && carrossel.atual() <= 1);
        anterior = carrossel.atual();
    }
    TEST_ASSERT_TRUE(agora - inicio <= Menu::Carrossel::duracao + Menu::Carrossel::intervaloTransicao);
    TEST_ASSERT_EQUAL_FLOAT(1, carrossel.atual());

    // Repetir a categoria atual não inicia uma transição.
    carrossel.navegar(1, agora);
    TEST_ASSERT_FALSE(carrossel.emTransicao());
}

static void teste_transicao_circular_e_interrompida() {
    Menu::Carrossel carrossel;
    uint32_t agora = 0;
    carrossel.fixar(0, agora);
    carrossel.navegar(4, agora);
    carrossel.atualizar(agora += 40);
    TEST_ASSERT_TRUE(carrossel.atual() < 0 && carrossel.atual() > -1);
    TEST_ASSERT_TRUE(concluirTransicao(carrossel, agora) > 1);
    TEST_ASSERT_EQUAL_FLOAT(4, carrossel.atual());

    // Uma nova tecla no meio do caminho parte da posição visível.
    carrossel.navegar(0, agora);
    carrossel.atualizar(agora += 40);
    const float meio = carrossel.atual();
    carrossel.navegar(1, agora);
    TEST_ASSERT_EQUAL_FLOAT(meio, carrossel.atual());
    carrossel.atualizar(agora += 40);
    TEST_ASSERT_TRUE(carrossel.atual() > meio);
    concluirTransicao(carrossel, agora);
    TEST_ASSERT_EQUAL_FLOAT(1, carrossel.atual());
}

static void teste_ritmo_do_icone() {
    Menu::Carrossel carrossel;
    carrossel.fixar(2, 1000);
    TEST_ASSERT_TRUE(carrossel.atualizar(1065) == Quadro::Nenhum);
    TEST_ASSERT_TRUE(carrossel.atualizar(1066) == Quadro::Centro);
    TEST_ASSERT_EQUAL_UINT32(66, carrossel.tempo(2));
    TEST_ASSERT_EQUAL_UINT32(0, carrossel.tempo(1));
    uint32_t agora = 1066;
    carrossel.navegar(3, agora);
    concluirTransicao(carrossel, agora);
    TEST_ASSERT_EQUAL_UINT32(66, carrossel.tempo(2));
    TEST_ASSERT_EQUAL_UINT32(0, carrossel.tempo(3));
}

// O redesenho do ícone parado cobre só 35 pontos para cada lado do centro.
static void teste_icones_das_categorias() {
    using Menu::QuadroIcone;
    static QuadroIcone quadro, repouso;
    for (size_t i = 0; i < Menu::quantidade; ++i) {
        const uint32_t ciclo = Menu::iconesCategorias[i].ciclo;
        bool animou = false;
        Menu::desenharCategoria(repouso, i, 0, 1);
        for (uint32_t t = 0; t < ciclo; t += 20) {
            Menu::desenharCategoria(quadro, i, t, 1);
            for (int y = 0; y < QuadroIcone::altura; ++y) {
                for (int x = 0; x < QuadroIcone::largura; ++x) {
                    if (quadro.em(x, y) != repouso.em(x, y)) animou = true;
                    if (quadro.em(x, y) == Menu::CorIcone::Fundo) continue;
                    TEST_ASSERT_TRUE(abs(x - QuadroIcone::largura / 2) < 35);
                    TEST_ASSERT_TRUE(y > 0 && y < QuadroIcone::altura - 1);
                }
            }
        }
        TEST_ASSERT_TRUE(animou);

        // As vizinhas ficam paradas, qualquer que seja a fase.
        Menu::desenharCategoria(repouso, i, 0, 0);
        Menu::desenharCategoria(quadro, i, ciclo / 3, 0);
        TEST_ASSERT_EQUAL_MEMORY(&repouso, &quadro, sizeof quadro);
    }
}

static void teste_mistura_de_cores() {
    TEST_ASSERT_EQUAL_HEX16(0x8CB3, Menu::misturar(0x8CB3, 0x3DFF, 0));
    TEST_ASSERT_EQUAL_HEX16(0x3DFF, Menu::misturar(0x8CB3, 0x3DFF, 1));
    TEST_ASSERT_EQUAL_HEX16(0x8410, Menu::misturar(0x0000, 0xFFFF, 0.5f));
}
