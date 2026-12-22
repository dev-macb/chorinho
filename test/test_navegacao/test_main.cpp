#include <core/Navegacao.h>
#include <core/MenuPrincipal.h>
#include <unity.h>
#include <core/Pasta.h>
#include <core/Espaco.h>
#include <core/Sistema.h>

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
        if (i != 4) TEST_ASSERT_FALSE(menu.aplicar(Menu::Acao::Confirmar));
        menu.aplicar(Menu::Acao::Baixo);
        TEST_ASSERT_EQUAL_UINT(0, menu.linha());
        menu.aplicar(Menu::Acao::Voltar);
        menu.aplicar(Menu::Acao::Direita);
    }
}

void teste_sobre_preserva_foco() {
    using Menu::Acao;
    Menu::Estado menu;
    menu.aplicar(Acao::Esquerda);
    menu.aplicar(Acao::Confirmar);
    menu.aplicar(Acao::Cima);
    TEST_ASSERT_EQUAL_STRING("Sobre", Menu::itens[menu.categoria()][menu.linha()]);
    const Acao saidas[] = {Acao::Voltar, Acao::Confirmar};
    for (auto saida : saidas) {
        TEST_ASSERT_TRUE(menu.aplicar(Acao::Confirmar));
        TEST_ASSERT_TRUE(menu.emSobre());
        TEST_ASSERT_FALSE(menu.aplicar(Acao::Baixo));
        TEST_ASSERT_TRUE(menu.aplicar(saida));
        TEST_ASSERT_FALSE(menu.emSobre());
        TEST_ASSERT_TRUE(menu.sobreSelecionado());
    }
}

void teste_sistema_confirmacoes() {
    using namespace Menu;
    using Pedido = Sistema::Pedido;
    Sistema sistema;
    sistema.abrir();
    TEST_ASSERT_EQUAL_UINT(0, sistema.linha());
    for (int i = 1; i <= 2; ++i) {
        sistema.aplicar(Acao::Baixo);
        TEST_ASSERT_TRUE(sistema.aplicar(Acao::Confirmar) == Pedido::Nenhum);
        TEST_ASSERT_FALSE(sistema.confirma());
        TEST_ASSERT_TRUE(sistema.aplicar(Acao::Confirmar) == Pedido::Nenhum);
        TEST_ASSERT_TRUE(sistema.fase() == Sistema::Fase::Lista);
        sistema.aplicar(Acao::Confirmar);
        sistema.aplicar(Acao::Direita);
        TEST_ASSERT_TRUE(sistema.aplicar(Acao::Voltar) == Pedido::Nenhum);
        TEST_ASSERT_EQUAL_UINT(i, sistema.linha());
        sistema.aplicar(Acao::Confirmar);
        TEST_ASSERT_FALSE(sistema.confirma());
        sistema.aplicar(Acao::Direita);
        const auto esperado = i == 1 ? Pedido::Reiniciar : Pedido::Restaurar;
        TEST_ASSERT_TRUE(sistema.aplicar(Acao::Confirmar) == esperado);
    }
}

void teste_sistema_erro_e_retorno() {
    using namespace Menu;
    Sistema sistema;
    sistema.abrir();
    sistema.aplicar(Acao::Cima);
    sistema.falha();
    TEST_ASSERT_TRUE(sistema.aplicar(Acao::Confirmar) == Sistema::Pedido::Nenhum);
    TEST_ASSERT_TRUE(sistema.fase() == Sistema::Fase::Lista);
    sistema.aplicar(Acao::Baixo);
    TEST_ASSERT_EQUAL_UINT(0, sistema.linha());
    sistema.aplicar(Acao::Confirmar);
    TEST_ASSERT_TRUE(sistema.fase() == Sistema::Fase::Fechado);
}

void teste_sd_selecao() {
    Menu::Estado e;
    e.aplicar(Menu::Acao::Esquerda);
    e.aplicar(Menu::Acao::Esquerda);
    e.aplicar(Menu::Acao::Confirmar);
    e.aplicar(Menu::Acao::Baixo);
    TEST_ASSERT_TRUE(e.cartaoSelecionado());
    TEST_ASSERT_EQUAL_STRING("Cartão SD", Menu::itens[e.categoria()][e.linha()]);
}

void teste_sd_retorno() {
    Cartao::Pasta p;
    TEST_ASSERT_FALSE(p.subir());
    p.linha = 9;
    TEST_ASSERT_TRUE(p.entrar("Música"));
    TEST_ASSERT_EQUAL_UINT(0, p.linha);
    p.linha = 4;
    TEST_ASSERT_TRUE(p.entrar("Disco"));
    TEST_ASSERT_EQUAL_STRING("/sd/Música/Disco", p.caminho);
    TEST_ASSERT_TRUE(p.subir());
    TEST_ASSERT_EQUAL_UINT(4, p.inicio());
    TEST_ASSERT_EQUAL_UINT(0, p.indice());
    TEST_ASSERT_TRUE(p.subir());
    TEST_ASSERT_EQUAL_STRING("/sd", p.caminho);
    TEST_ASSERT_EQUAL_UINT(8, p.inicio());
    TEST_ASSERT_EQUAL_UINT(1, p.indice());
}

void teste_sd_limites() {
    Cartao::Pasta p;
    TEST_ASSERT_FALSE(p.entrar(".."));
    TEST_ASSERT_FALSE(p.entrar("a/b"));
    char nome[256];
    memset(nome, 'a', 255);
    nome[255] = 0;
    TEST_ASSERT_FALSE(p.entrar(nome));
    for (int i = 0; i < 32; ++i) TEST_ASSERT_TRUE(p.entrar("x"));
    TEST_ASSERT_FALSE(p.entrar("y"));
    TEST_ASSERT_EQUAL_UINT(32, p.nivel);
    TEST_ASSERT_EQUAL_UINT(5, Cartao::trecho("ação.txt", 3));
    TEST_ASSERT_EQUAL_UINT(3, Cartao::trecho("abc", 30));
}

void teste_interno_selecao() {
    Menu::Estado e;
    e.aplicar(Menu::Acao::Esquerda);
    e.aplicar(Menu::Acao::Esquerda);
    e.aplicar(Menu::Acao::Confirmar);
    e.aplicar(Menu::Acao::Cima);
    TEST_ASSERT_TRUE(e.internoSelecionado());
    TEST_ASSERT_FALSE(e.cartaoSelecionado());
    TEST_ASSERT_EQUAL_STRING("Interno", Menu::itens[e.categoria()][e.linha()]);
}

void teste_espaco() {
    Espaco dados{1536, 384};
    TEST_ASSERT_TRUE(dados.valido());
    TEST_ASSERT_EQUAL_UINT(1152, dados.livre());
    TEST_ASSERT_EQUAL_UINT(50, dados.barra());
    TEST_ASSERT_EQUAL_UINT(25, dados.percentual());
    dados.usado = dados.total;
    TEST_ASSERT_EQUAL_UINT(0, dados.livre());
    TEST_ASSERT_EQUAL_UINT(200, dados.barra());
    TEST_ASSERT_EQUAL_UINT(100, dados.percentual());
    dados.usado = 0;
    TEST_ASSERT_EQUAL_UINT(1536, dados.livre());
    TEST_ASSERT_EQUAL_UINT(0, dados.barra());
    TEST_ASSERT_EQUAL_UINT(0, dados.percentual());
    dados.usado = 1537;
    TEST_ASSERT_FALSE(dados.valido());
    dados = {};
    TEST_ASSERT_FALSE(dados.valido());
    TEST_ASSERT_EQUAL_UINT(0, dados.barra());
    TEST_ASSERT_EQUAL_UINT(0, dados.percentual());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(teste_interno_selecao);
    RUN_TEST(teste_espaco);
    RUN_TEST(teste_sd_selecao);
    RUN_TEST(teste_sd_retorno);
    RUN_TEST(teste_sd_limites);
    RUN_TEST(teste_sistema_confirmacoes);
    RUN_TEST(teste_sistema_erro_e_retorno);
    RUN_TEST(teste_sobre_preserva_foco);
    RUN_TEST(teste_listas_circulares);
    RUN_TEST(teste_carrossel_circular);
    RUN_TEST(teste_enter_abre_e_volta_em_cada_categoria);
    RUN_TEST(teste_atalho_voltar_preserva_categoria);
    RUN_TEST(teste_voltar_na_raiz_preserva_selecao);
    RUN_TEST(teste_voltar_restaura_selecao_anterior);
    RUN_TEST(teste_pilha_cheia_preserva_selecao);
    return UNITY_END();
}
