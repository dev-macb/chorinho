#include <core/SequenciaAbertura.h>
#include <unity.h>
#include <core/Disfarce.h>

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

void teste_disfarce_bloqueia_teclas_ate_soltar() {
    using Bloqueio::Evento;
    Bloqueio::Controle controle;
    TEST_ASSERT_TRUE(controle.atualizar(0, false, false) == Evento::Menu);
    TEST_ASSERT_TRUE(controle.atualizar(10, true, false) == Evento::Entrar);
    TEST_ASSERT_TRUE(controle.atualizar(50, false, true) == Evento::Animar);
    TEST_ASSERT_TRUE(controle.atualizar(80, true, true) == Evento::Sair);
    TEST_ASSERT_TRUE(controle.atualizar(90, false, true) == Evento::Aguardar);
    TEST_ASSERT_TRUE(controle.atualizar(100, false, false) == Evento::Menu);
    TEST_ASSERT_TRUE(controle.atualizar(110, false, true) == Evento::Menu);
}

void teste_passeio_repete_mesmo_com_estouro_do_relogio() {
    Bloqueio::Controle controle;
    controle.atualizar(UINT32_MAX - 19, true, false);
    controle.atualizar(20, false, false);
    TEST_ASSERT_EQUAL_UINT32(40, controle.instante());
    controle.atualizar(63980, false, false);
    TEST_ASSERT_EQUAL_UINT32(0, controle.instante());
    const auto fim = Passeio::pose(63999);
    const auto inicio = Passeio::pose(0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, inicio.x, fim.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, inicio.y, fim.y);
    TEST_ASSERT_EQUAL_FLOAT(inicio.rumo, fim.rumo);
    TEST_ASSERT_TRUE(Passeio::pose(2000).andando > 0.9f);
    TEST_ASSERT_TRUE(Passeio::pose(5100).farejo > 0.9f);
}

void teste_bloqueio_inicial() {
    using Bloqueio::Evento;
    Bloqueio::Controle controle;
    controle.iniciar(5000, true);
    TEST_ASSERT_TRUE(controle.bloqueado());
    TEST_ASSERT_TRUE(controle.atualizar(5010, false, true) == Evento::Animar);
    TEST_ASSERT_EQUAL_UINT(10, controle.instante());
    TEST_ASSERT_TRUE(controle.atualizar(5050, true, false) == Evento::Sair);
    controle.iniciar(9000, false);
    TEST_ASSERT_TRUE(controle.atualizar(9010, false, false) == Evento::Menu);
    TEST_ASSERT_TRUE(controle.atualizar(9020, true, false) == Evento::Entrar);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(teste_bloqueio_inicial);
    RUN_TEST(teste_disfarce_bloqueia_teclas_ate_soltar);
    RUN_TEST(teste_passeio_repete_mesmo_com_estouro_do_relogio);
    RUN_TEST(teste_banner_inverte_uma_vez_por_130_ms);
    RUN_TEST(teste_corrida_dura_duas_voltas);
    RUN_TEST(teste_atualizacao_atrasada_nao_reinicia_abertura);
    return UNITY_END();
}
