#pragma once
#include "../../src/ui/Layout.h"

#include <unity.h>
#include <core/interface/Desenho.h>
#include "../../src/ui/componentes/Icones.h"

template<class Linha, size_t N>
static void verificarMapa(const Linha (&mapa)[N]) {
    Linha resultado[N] = {};
    unsigned escritas = 0, pixels = 0;
    Desenho::trechos(mapa, [&](unsigned x, unsigned y, unsigned largura) {
        TEST_ASSERT_TRUE(y < N && largura && x + largura <= N);
        ++escritas;
        pixels += largura;
        for (unsigned i = x; i < x + largura; ++i)
            resultado[y] |= 1u << (N - 1 - i);
    });
    TEST_ASSERT_EQUAL_MEMORY(mapa, resultado, sizeof resultado);
    TEST_ASSERT_TRUE(escritas <= pixels);
}

static void teste_icones() {
    for (const auto& mapa : Icones::categorias) verificarMapa(mapa);
    for (const auto& mapa : Icones::simbolos) verificarMapa(mapa);
    const uint8_t cheio[8] = {255,255,255,255,255,255,255,255};
    unsigned escritas = 0;
    Desenho::trechos(cheio, [&](int, int, int) { ++escritas; });
    TEST_ASSERT_EQUAL_UINT(8, escritas);
}

static void teste_barras() {
    using Desenho::Faixa;
    auto cor = [](int y, int h) {
        return y < h ? Faixa::Corpo : y < h + 2 ? Faixa::Marca : Faixa::Fundo;
    };
    for (int antes = 0; antes <= 46; ++antes) {
        for (int depois = 0; depois <= 46; ++depois) {
            Faixa pixels[48];
            for (int y = 0; y < 48; ++y) pixels[y] = cor(y, antes);
            int escritas = 0;
            Desenho::atualizarBarra(antes, depois, [&](int base, int altura, Faixa faixa) {
                TEST_ASSERT_TRUE(base >= 0 && altura > 0 && base + altura <= 48);
                ++escritas;
                for (int y = base; y < base + altura; ++y) pixels[y] = faixa;
            });
            TEST_ASSERT_EQUAL_INT(antes == depois ? 0 : 2, escritas);
            for (int y = 0; y < 48; ++y) TEST_ASSERT_TRUE(pixels[y] == cor(y, depois));
        }
    }
}

static void teste_layout_regioes() {
    using namespace Layout;
    TEST_ASSERT_TRUE(Lista::topo >= conteudo);
    TEST_ASSERT_TRUE(Lista::y(Lista::visiveis - 1) + Lista::altura <= altura - 12);
    TEST_ASSERT_TRUE(Lista::texto > Lista::icone + 16);
    TEST_ASSERT_TRUE(Lista::direita < margem + Lista::largura);
    TEST_ASSERT_TRUE(margem + Lista::largura <= Lista::trilho);
    TEST_ASSERT_TRUE(Lista::trilho + 3 <= largura);
    TEST_ASSERT_TRUE(Fonte::alturaDestaque + 4 <= Lista::altura);
    TEST_ASSERT_TRUE(Confirmacao::esquerda + Confirmacao::largura < Confirmacao::direita);
    TEST_ASSERT_EQUAL_INT(largura - margem, Confirmacao::direita + Confirmacao::largura);
    for (unsigned i = 0; i < 6; ++i) {
        TEST_ASSERT_TRUE(Grade::x(i) + Grade::largura <= largura);
        TEST_ASSERT_TRUE(Grade::y(i) >= conteudo);
        TEST_ASSERT_TRUE(Grade::y(i) + Grade::altura <= altura - 12);
    }
}

static void teste_layout_mudanca_de_foco() {
    for (unsigned antes = 0; antes < 8; ++antes) {
        for (unsigned atual = 0; atual < 8; ++atual) {
            const auto linhas = Menu::Linhas::mudanca(antes, atual);
            const unsigned inicio = Menu::inicioLista(atual);
            const bool mudouPagina = inicio != Menu::inicioLista(antes);
            TEST_ASSERT_EQUAL(mudouPagina, linhas.completa());
            for (unsigned i = 0; i < Menu::linhasVisiveis; ++i) {
                const bool afetada = mudouPagina || i + inicio == antes || i + inicio == atual;
                TEST_ASSERT_EQUAL(afetada, linhas.inclui(i));
            }
        }
    }
}
