#pragma once
#include <core/interface/MetricasUI.h>
#include <unity.h>

static void teste_metricas_custo() {
    MetricasUI::Janela j;
    TEST_ASSERT_EQUAL_UINT32(0, j.media());
    TEST_ASSERT_EQUAL_UINT32(0, j.hz100(0));
    TEST_ASSERT_EQUAL_UINT32(0, j.percentual100(0));
    j.registrar(15000, true);
    j.registrar(5000, false);
    TEST_ASSERT_EQUAL_UINT32(10000, j.media());
    TEST_ASSERT_EQUAL_UINT32(15000, j.pico);
    TEST_ASSERT_EQUAL_UINT32(400, j.hz100(500000));
    TEST_ASSERT_EQUAL_UINT32(400, j.percentual100(500000));
    j.amostrar(100000, 70000);
    j.amostrar(100000, 80000);
    TEST_ASSERT_EQUAL_UINT32(70000, j.minimo);
    TEST_ASSERT_EQUAL_UINT32(80000, j.livre);
    TEST_ASSERT_EQUAL_UINT32(30000, j.usado);
}

static void teste_metricas_aninhadas() {
    using namespace MetricasUI;
    Coletor c;
    unsigned emitidas = 0;
    auto fechar = [&](const Janela& j, uint32_t intervalo) {
        ++emitidas;
        TEST_ASSERT_EQUAL_STRING("menu", j.tela);
        TEST_ASSERT_EQUAL_UINT32(1000, intervalo);
        TEST_ASSERT_EQUAL_UINT32(1, j.completas);
        TEST_ASSERT_EQUAL_UINT32(1, j.parciais);
        TEST_ASSERT_EQUAL_UINT32(350, j.total);
    };
    c.iniciar(100, true);
    c.iniciar(120, false);
    c.identificar("menu");
    c.terminar(160, fechar);
    TEST_ASSERT_EQUAL_UINT32(0, c.janela.quantidade());
    c.terminar(400, fechar);
    c.iniciar(500, false);
    c.terminar(550, fechar);
    c.iniciar(1100, true);
    c.identificar("relogio");
    c.terminar(1500, fechar);
    TEST_ASSERT_EQUAL_UINT32(1, emitidas);
    TEST_ASSERT_EQUAL_STRING("relogio", c.janela.tela);
    TEST_ASSERT_EQUAL_UINT32(400, c.janela.total);
}

static void teste_metricas_janela_e_estouro() {
    using namespace MetricasUI;
    Coletor c;
    const uint32_t base = UINT32_MAX - 30;
    unsigned emitidas = 0;
    auto fechar = [&](const Janela& j, uint32_t intervalo) {
        TEST_ASSERT_EQUAL_UINT32(5000000, intervalo);
        TEST_ASSERT_EQUAL_STRING("bloqueio", j.tela);
        TEST_ASSERT_EQUAL_UINT32(emitidas ? 0 : 50, j.total);
        TEST_ASSERT_EQUAL_UINT32(emitidas ? 0 : 20, j.hz100(intervalo));
        ++emitidas;
    };
    c.iniciar(base, true);
    c.identificar("bloqueio");
    c.terminar(base + 50, fechar);
    c.atualizar(base + 4999999, fechar);
    TEST_ASSERT_EQUAL_UINT32(0, emitidas);
    c.atualizar(base + 5000000, fechar);
    c.atualizar(base + 10000000, fechar);
    TEST_ASSERT_EQUAL_UINT32(2, emitidas);
}
