#include <core/SequenciaAbertura.h>
#include <unity.h>

using Abertura::Etapa;
using Abertura::etapaEm;

void setUp() {}
void tearDown() {}

void teste_banner_inverte_uma_vez_por_130_ms() {
    TEST_ASSERT_TRUE(etapaEm(0) == Etapa::Banner);
    TEST_ASSERT_TRUE(etapaEm(449) == Etapa::Banner);
    TEST_ASSERT_TRUE(etapaEm(450) == Etapa::Invertido);
    TEST_ASSERT_TRUE(etapaEm(579) == Etapa::Invertido);
    TEST_ASSERT_TRUE(etapaEm(580) == Etapa::Banner);
}

void teste_corrida_dura_duas_voltas() {
    TEST_ASSERT_TRUE(etapaEm(759) == Etapa::Banner);
    TEST_ASSERT_TRUE(etapaEm(760) == Etapa::Cachorro);
    TEST_ASSERT_TRUE(etapaEm(1860) == Etapa::Cachorro);
    TEST_ASSERT_TRUE(etapaEm(2959) == Etapa::Cachorro);
    TEST_ASSERT_TRUE(etapaEm(2960) == Etapa::Concluida);
}

void teste_atualizacao_atrasada_nao_reinicia_abertura() {
    TEST_ASSERT_TRUE(etapaEm(5000) == Etapa::Concluida);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(teste_banner_inverte_uma_vez_por_130_ms);
    RUN_TEST(teste_corrida_dura_duas_voltas);
    RUN_TEST(teste_atualizacao_atrasada_nao_reinicia_abertura);
    return UNITY_END();
}
