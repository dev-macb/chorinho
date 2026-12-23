#pragma once
#include <core/armazenamento/OperacaoSD.h>
#include <unity.h>
#include <initializer_list>

static void teste_sd_indicador() {
    using namespace Cartao;
    CicloSD ciclo;
    const uint32_t inicio = UINT32_MAX - 60;
    ciclo.iniciar(Operacao::Ler, inicio);
    TEST_ASSERT_FALSE(ciclo.exibir());
    TEST_ASSERT_TRUE(ciclo.consultar(inicio + 119, 800) == Situacao::Aguardar);
    TEST_ASSERT_TRUE(ciclo.consultar(inicio + 120, 800) == Situacao::Exibir);
    TEST_ASSERT_TRUE(ciclo.consultar(inicio + 121, 800) == Situacao::Aguardar);
    ciclo.publicar(true);
    TEST_ASSERT_TRUE(ciclo.consultar(inicio + 122, 800) == Situacao::Sucesso);

    ciclo.iniciar(Operacao::Ler, 500);
    TEST_ASSERT_FALSE(ciclo.exibir());
    TEST_ASSERT_TRUE(ciclo.consultar(501, 800) == Situacao::Aguardar);
    ciclo.publicar(false);
    TEST_ASSERT_TRUE(ciclo.consultar(502, 800) == Situacao::Falha);
}

static void teste_sd_montagem_e_cancelamento() {
    using namespace Cartao;
    CicloSD ciclo;
    ciclo.iniciar(Operacao::Montar, 100);
    TEST_ASSERT_TRUE(ciclo.exibir());
    ciclo.publicar(true);
    TEST_ASSERT_TRUE(ciclo.consultar(899, 800) == Situacao::Aguardar);
    TEST_ASSERT_TRUE(ciclo.consultar(900, 800) == Situacao::Sucesso);

    for (auto tipo : {Operacao::Montar, Operacao::Ler}) {
        ciclo.iniciar(tipo, 1000);
        ciclo.cancelarLeitura();
        TEST_ASSERT_TRUE(ciclo.consultar(1010, 800) == Situacao::Aguardar);
        ciclo.publicar(true);
        TEST_ASSERT_TRUE(ciclo.consultar(1020, 800) == Situacao::Cancelada);
    }
}

static void teste_sd_proteger_escritas() {
    using namespace Cartao;
    CicloSD ciclo;
    for (auto tipo : {Operacao::Excluir, Operacao::SalvarNome, Operacao::Formatar, Operacao::Transferir}) {
        ciclo.iniciar(tipo, 0);
        TEST_ASSERT_EQUAL(tipo == Operacao::Formatar || tipo == Operacao::Transferir, ciclo.exibir());
        ciclo.cancelarLeitura();
        ciclo.publicar(true);
        TEST_ASSERT_TRUE(ciclo.consultar(10, 500) == Situacao::Sucesso);
    }
}
