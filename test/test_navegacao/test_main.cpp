#include <Navegacao.h>
#include <MenuPrincipal.h>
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

void teste_carrossel_circular() {
    Menu::Estado menu;
    TEST_ASSERT_EQUAL_UINT(0, menu.categoria());
    TEST_ASSERT_FALSE(menu.aplicar(Menu::Acao::Voltar));
    TEST_ASSERT_TRUE(menu.aplicar(Menu::Acao::Esquerda));
    TEST_ASSERT_EQUAL_UINT(4, menu.categoria());
    TEST_ASSERT_TRUE(menu.aplicar(Menu::Acao::Direita));
    TEST_ASSERT_EQUAL_UINT(0, menu.categoria());
}

void teste_enter_abre_e_volta_em_cada_categoria() {
    Menu::Estado menu;
    TEST_ASSERT_EQUAL_UINT(5, Menu::quantidade);
    for (size_t i = 0; i < Menu::quantidade; ++i) {
        TEST_ASSERT_TRUE(menu.aplicar(Menu::Acao::Confirmar));
        TEST_ASSERT_TRUE(menu.noSubmenu());
        TEST_ASSERT_EQUAL_UINT(i, menu.categoria());
        TEST_ASSERT_FALSE(menu.aplicar(Menu::Acao::Direita));
        TEST_ASSERT_FALSE(menu.aplicar(Menu::Acao::Esquerda));
        TEST_ASSERT_TRUE(menu.aplicar(Menu::Acao::Confirmar));
        TEST_ASSERT_FALSE(menu.noSubmenu());
        TEST_ASSERT_EQUAL_UINT(i, menu.categoria());
        menu.aplicar(Menu::Acao::Direita);
    }
}

void teste_atalho_voltar_preserva_categoria() {
    Menu::Estado menu;
    menu.aplicar(Menu::Acao::Direita);
    menu.aplicar(Menu::Acao::Confirmar);
    TEST_ASSERT_FALSE(menu.aplicar(Menu::Acao::Nenhuma));
    TEST_ASSERT_TRUE(menu.aplicar(Menu::Acao::Voltar));
    TEST_ASSERT_FALSE(menu.noSubmenu());
    TEST_ASSERT_EQUAL_STRING("Módulos", Menu::nomes[menu.categoria()]);
}

void teste_listas_circulares() {
    Menu::Estado menu;
    const size_t totais[] = {3, 7, 7, 3, 7};
    for (size_t i = 0; i < Menu::quantidade; ++i) {
        menu.aplicar(Menu::Acao::Confirmar);
        TEST_ASSERT_EQUAL_UINT(totais[i], menu.total());
        TEST_ASSERT_EQUAL_STRING("Voltar", Menu::itens[i][menu.linha()]);
        menu.aplicar(Menu::Acao::Cima);
        TEST_ASSERT_EQUAL_UINT(totais[i] - 1, menu.linha());
        TEST_ASSERT_FALSE(menu.aplicar(Menu::Acao::Confirmar));
        menu.aplicar(Menu::Acao::Baixo);
        TEST_ASSERT_EQUAL_UINT(0, menu.linha());
        menu.aplicar(Menu::Acao::Voltar);
        menu.aplicar(Menu::Acao::Direita);
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(teste_listas_circulares);
    RUN_TEST(teste_carrossel_circular);
    RUN_TEST(teste_enter_abre_e_volta_em_cada_categoria);
    RUN_TEST(teste_atalho_voltar_preserva_categoria);
    RUN_TEST(teste_voltar_na_raiz_preserva_selecao);
    RUN_TEST(teste_voltar_restaura_selecao_anterior);
    RUN_TEST(teste_pilha_cheia_preserva_selecao);
    return UNITY_END();
}
