#include <Navegacao.h>
#include <unity.h>

void setUp() {}
void tearDown() {}

void teste_voltar_na_raiz_preserva_selecao() {
    Navegacao<2> menu;
    menu.selecionar(2);
    TEST_ASSERT_FALSE(menu.voltar());
    TEST_ASSERT_EQUAL_UINT(2, menu.selecionado());
}

void teste_voltar_restaura_selecao_anterior() {
    Navegacao<2> menu;
    menu.selecionar(3);
    TEST_ASSERT_TRUE(menu.entrar());
    menu.selecionar(1);
    TEST_ASSERT_TRUE(menu.voltar());
    TEST_ASSERT_EQUAL_UINT(3, menu.selecionado());
    TEST_ASSERT_TRUE(menu.entrar());
    TEST_ASSERT_EQUAL_UINT(0, menu.selecionado());
}

void teste_pilha_cheia_preserva_selecao() {
    Navegacao<2> menu;
    TEST_ASSERT_TRUE(menu.entrar());
    menu.selecionar(4);
    TEST_ASSERT_FALSE(menu.entrar());
    TEST_ASSERT_EQUAL_UINT(4, menu.selecionado());
    TEST_ASSERT_TRUE(menu.voltar());
    TEST_ASSERT_FALSE(menu.voltar());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(teste_voltar_na_raiz_preserva_selecao);
    RUN_TEST(teste_voltar_restaura_selecao_anterior);
    RUN_TEST(teste_pilha_cheia_preserva_selecao);
    return UNITY_END();
}
