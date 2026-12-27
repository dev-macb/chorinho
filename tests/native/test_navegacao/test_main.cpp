#include <core/interface/Navegacao.h>
#include <core/armazenamento/EditorTexto.h>
#include <core/teclado/Teclado.h>
#include <core/sistema/Diagnostico.h>
#include <core/armazenamento/AcoesSD.h>
#include <core/armazenamento/TransferenciaSD.h>
#include <core/interface/EntradaTexto.h>
#include <core/interface/MenuPrincipal.h>
#include <unity.h>
#include "test_desenho.h"
#include "test_carrossel.h"
#include "test_explorador.h"
#include "test_operacao_sd.h"
#include "test_metricas_ui.h"
#include "test_quebra_texto.h"
#include <core/relogio/Relogio.h>
#include <core/armazenamento/OrdemSD.h>
#include <core/armazenamento/Leitor.h>
#include <core/audio/Wav.h>
#include <core/audio/Captura.h>
#include <core/audio/Mp3.h>
#include <core/teclado/Simulacao.h>
#include <core/armazenamento/ControleSD.h>
#include <core/interface/Rolagem.h>
#include <core/armazenamento/Espaco.h>
#include <core/sistema/Sistema.h>
#include <config/PerfilJson.h>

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
    TEST_ASSERT_TRUE(menu.voltar());
    TEST_ASSERT_TRUE(menu.entrar(primeiraOpcao));
    TEST_ASSERT_EQUAL_UINT(1, menu.selecionado());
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
        menu.aplicar(Menu::Acao::Cima);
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
    const size_t totais[] = {3, 7, 5, 3, 7};
    for (size_t i = 0; i < Menu::quantidade; ++i) {
        menu.aplicar(Menu::Acao::Confirmar);
        TEST_ASSERT_EQUAL_UINT(totais[i], menu.total());
        TEST_ASSERT_EQUAL_UINT(1, menu.linha());
        menu.aplicar(Menu::Acao::Cima);
        TEST_ASSERT_EQUAL_STRING("Voltar", menu.item(menu.linha()).nome);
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
    menu.aplicar(Acao::Cima);
    TEST_ASSERT_EQUAL_STRING("Sobre", menu.item(menu.linha()).nome);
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

void teste_tela_notificacao() {
    using namespace Menu;
    Estado menu;
    menu.aplicar(Acao::Numero5);
    TEST_ASSERT_TRUE(menu.dataHoraSelecionada());
    menu.aplicar(Acao::Cima);
    const char* ordem[] = {"Voltar", "Data e Hora", "Tela e Notificação", "Energia",
                           "Armazenamento", "Conectividade", "Sobre"};
    for (auto nome : ordem) {
        TEST_ASSERT_EQUAL_STRING(nome, menu.item(menu.linha()).nome);
        TEST_ASSERT_EQUAL(!strcmp(nome, "Data e Hora"), menu.dataHoraSelecionada());
        TEST_ASSERT_EQUAL(!strcmp(nome, "Tela e Notificação"), menu.telaSelecionada());
        TEST_ASSERT_EQUAL(!strcmp(nome, "Energia"), menu.energiaSelecionada());
        TEST_ASSERT_EQUAL(!strcmp(nome, "Armazenamento"), menu.armazenamentoSelecionado());
        TEST_ASSERT_EQUAL(!strcmp(nome, "Conectividade"), menu.conectividadeSelecionada());
        TEST_ASSERT_EQUAL(!strcmp(nome, "Sobre"), menu.sobreSelecionado());
        menu.aplicar(Acao::Baixo);
    }
    TEST_ASSERT_EQUAL_UINT(0, menu.linha());
    auto linha = PainelTela::Voltar;
    for (auto nome : {"Voltar", "Brilho", "Áudio", "Apagar tela após", "Iniciar na tela de bloqueio"}) {
        TEST_ASSERT_EQUAL_STRING(nome, PainelTela::nomes[linha]);
        linha = PainelTela::mover(linha, true);
    }
    TEST_ASSERT_EQUAL_UINT(PainelTela::Voltar, linha);
    TEST_ASSERT_EQUAL_UINT(PainelTela::Bloqueio, PainelTela::mover(linha, false));
}

void teste_consultar_bateria() {
    using namespace Menu;
    Sistema painel;
    painel.abrirEnergia();
    TEST_ASSERT_EQUAL_UINT(3, painel.quantidade());
    painel.aplicar(Acao::Baixo);
    for (auto saida : {Acao::Confirmar, Acao::Voltar}) {
        painel.aplicar(Acao::Confirmar);
        TEST_ASSERT_TRUE(painel.fase() == Sistema::Fase::Bateria);
        painel.aplicar(Acao::Direita);
        TEST_ASSERT_TRUE(painel.fase() == Sistema::Fase::Bateria);
        painel.aplicar(saida);
        TEST_ASSERT_TRUE(painel.fase() == Sistema::Fase::Lista);
        TEST_ASSERT_EQUAL_UINT(2, painel.linha());
    }
    painel.aplicar(Acao::Voltar);
    TEST_ASSERT_TRUE(painel.fase() == Sistema::Fase::Fechado);
}

void teste_sistema_confirmacoes() {
    using namespace Menu;
    using Pedido = Sistema::Pedido;
    Sistema sistema;
    sistema.abrirEnergia();
    TEST_ASSERT_EQUAL_UINT(1, sistema.linha());
    for (auto esperado : {Pedido::Reiniciar, Pedido::Restaurar}) {
        if (esperado == Pedido::Restaurar) {
            sistema.abrirArmazenamento();
            TEST_ASSERT_TRUE(sistema.emArmazenamento());
            TEST_ASSERT_EQUAL_UINT(1, sistema.linha());
            sistema.aplicar(Acao::Baixo);
            sistema.aplicar(Acao::Baixo);
        }
        TEST_ASSERT_TRUE(sistema.pedido() == esperado);
        TEST_ASSERT_TRUE(sistema.aplicar(Acao::Confirmar) == Pedido::Nenhum);
        TEST_ASSERT_FALSE(sistema.confirma());
        TEST_ASSERT_TRUE(sistema.aplicar(Acao::Confirmar) == Pedido::Nenhum);
        TEST_ASSERT_TRUE(sistema.fase() == Sistema::Fase::Lista);
        sistema.aplicar(Acao::Confirmar);
        sistema.aplicar(Acao::Direita);
        TEST_ASSERT_TRUE(sistema.aplicar(Acao::Voltar) == Pedido::Nenhum);
        TEST_ASSERT_EQUAL_UINT(esperado == Pedido::Reiniciar ? 1 : 3, sistema.linha());
        sistema.aplicar(Acao::Confirmar);
        TEST_ASSERT_FALSE(sistema.confirma());
        sistema.aplicar(Acao::Direita);
        TEST_ASSERT_TRUE(sistema.aplicar(Acao::Confirmar) == esperado);
    }
}

void teste_sistema_erro_e_retorno() {
    using namespace Menu;
    Sistema sistema;
    sistema.abrirArmazenamento();
    sistema.aplicar(Acao::Baixo);
    sistema.aplicar(Acao::Baixo);
    sistema.falha();
    sistema.aplicar(Acao::Confirmar);
    TEST_ASSERT_TRUE(sistema.fase() == Sistema::Fase::Lista);
    TEST_ASSERT_TRUE(sistema.pedido() == Sistema::Pedido::Restaurar);
    sistema.aplicar(Acao::Voltar);
    TEST_ASSERT_FALSE(sistema.emArmazenamento());
    TEST_ASSERT_TRUE(sistema.fase() == Sistema::Fase::Fechado);
}

void teste_sd_selecao() {
    Menu::Estado e;
    e.aplicar(Menu::Acao::Esquerda);
    e.aplicar(Menu::Acao::Esquerda);
    e.aplicar(Menu::Acao::Confirmar);
    TEST_ASSERT_TRUE(e.cartaoSelecionado());
    TEST_ASSERT_EQUAL_STRING("Cartão SD", e.item(e.linha()).nome);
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
    e.aplicar(Menu::Acao::Baixo);
    TEST_ASSERT_TRUE(e.internoSelecionado());
    TEST_ASSERT_FALSE(e.cartaoSelecionado());
    TEST_ASSERT_EQUAL_STRING("Interno", e.item(e.linha()).nome);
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

void teste_atalhos_numericos() {
    using namespace Menu;
    Estado e;
    for (size_t i = 0; i < quantidade; ++i) {
        TEST_ASSERT_TRUE(e.aplicar(Acao(int(Acao::Numero1) + i)));
        TEST_ASSERT_TRUE(e.noSubmenu());
        TEST_ASSERT_EQUAL_UINT(i, e.categoria());
        TEST_ASSERT_EQUAL_UINT(1, e.linha());
        TEST_ASSERT_FALSE(e.aplicar(Acao::Numero1));
        TEST_ASSERT_TRUE(e.aplicar(Acao::Voltar));
        TEST_ASSERT_EQUAL_UINT(i, e.categoria());
    }
}

void teste_confirmacao_sd() {
    using Menu::Acao;
    using Resultado = Cartao::Confirmacao::Resultado;
    Cartao::Confirmacao c;
    TEST_ASSERT_TRUE(c.aplicar(Acao::Confirmar) == Resultado::Cancelar);
    TEST_ASSERT_TRUE(c.aplicar(Acao::Direita) == Resultado::Aguardar);
    TEST_ASSERT_TRUE(c.aplicar(Acao::Voltar) == Resultado::Cancelar);
    c = {};
    TEST_ASSERT_FALSE(c.selecionado);
    c.aplicar(Acao::Direita);
    c.aplicar(Acao::Esquerda);
    TEST_ASSERT_TRUE(c.aplicar(Acao::Confirmar) == Resultado::Cancelar);
    c.aplicar(Acao::Direita);
    TEST_ASSERT_TRUE(c.aplicar(Acao::Confirmar) == Resultado::Confirmar);
}

void teste_rodape_sd() {
    TEST_ASSERT_EQUAL_INT(0, Rolagem::deslocamento(2000, 0));
    TEST_ASSERT_EQUAL_INT(5, Rolagem::deslocamento(1300, 20, 20));
    TEST_ASSERT_EQUAL_INT(0, Rolagem::deslocamento(1200, 20));
    TEST_ASSERT_EQUAL_INT(10, Rolagem::deslocamento(1550, 20));
    TEST_ASSERT_EQUAL_INT(20, Rolagem::deslocamento(1900, 20));
    TEST_ASSERT_EQUAL_INT(20, Rolagem::deslocamento(3099, 20));
    TEST_ASSERT_EQUAL_INT(0, Rolagem::deslocamento(3100, 20));
    TEST_ASSERT_EQUAL_INT(0, Rolagem::deslocamento(1500, -1));
}

void teste_sd_ordem_alfabetica() {
    using namespace Cartao;
    const Entrada nomes[] = {{"Zebra.txt", false}, {"beta.txt", false},
                             {"Áudio", true}, {"ação.txt", false}, {"Fotos", true}};
    Entrada itens[4];
    Faixa inicio{itens, 4, 0};
    for (const auto& nome : nomes) inicio.incluir(nome, false);
    TEST_ASSERT_EQUAL_STRING("Áudio", itens[0].nome);
    TEST_ASSERT_EQUAL_STRING("Fotos", itens[1].nome);
    TEST_ASSERT_EQUAL_STRING("ação.txt", itens[2].nome);
    TEST_ASSERT_EQUAL_STRING("beta.txt", itens[3].nome);
    Faixa fim{itens, 2, 0};
    for (const auto& nome : nomes) fim.incluir(nome, true);
    TEST_ASSERT_EQUAL_STRING("beta.txt", itens[0].nome);
    TEST_ASSERT_EQUAL_STRING("Zebra.txt", itens[1].nome);
    TEST_ASSERT_TRUE(comparar({"açaí", false}, {"adjunto", false}) < 0);
    TEST_ASSERT_TRUE(comparar({"a", false}, {"á", false}) != 0);
}

void teste_formatacao_somente_em_armazenamento() {
    using namespace Menu;
    Sistema s;
    s.abrirArmazenamento();
    TEST_ASSERT_TRUE(s.emArmazenamento());
    TEST_ASSERT_EQUAL_UINT(5, s.quantidade());
    TEST_ASSERT_EQUAL_UINT(1, s.linha());
    s.aplicar(Acao::Cima);
    s.aplicar(Acao::Cima);
    TEST_ASSERT_TRUE(s.aplicar(Acao::Confirmar) == Sistema::Pedido::PrepararFormato);
    TEST_ASSERT_TRUE(s.fase() == Sistema::Fase::Lista);
    TEST_ASSERT_EQUAL_UINT(4, s.linha());
    TEST_ASSERT_FALSE(s.confirma());
    s.aplicar(Acao::Baixo);
    TEST_ASSERT_EQUAL_UINT(0, s.linha());
    s.aplicar(Acao::Voltar);
    TEST_ASSERT_TRUE(s.fase() == Sistema::Fase::Fechado);
}

void teste_sistema_sd() {
    using namespace Menu;
    Sistema s;
    s.abrirArmazenamento();
    TEST_ASSERT_TRUE(s.emArmazenamento());
    for (auto pedido : {Sistema::Pedido::Importar, Sistema::Pedido::Exportar}) {
        s.aplicar(Acao::Confirmar);
        TEST_ASSERT_FALSE(s.confirma());
        TEST_ASSERT_TRUE(s.aplicar(Acao::Confirmar) == Sistema::Pedido::Nenhum);
        s.aplicar(Acao::Confirmar);
        s.aplicar(Acao::Direita);
        TEST_ASSERT_TRUE(s.aplicar(Acao::Confirmar) == pedido);
        TEST_ASSERT_TRUE(s.fase() == Sistema::Fase::Ocupado);
        TEST_ASSERT_TRUE(s.aplicar(Acao::Confirmar) == Sistema::Pedido::Nenhum);
        s.concluir(true, "OK");
        s.aplicar(Acao::Voltar);
        TEST_ASSERT_TRUE(s.emArmazenamento());
        TEST_ASSERT_TRUE(s.pedido() == pedido);
        s.aplicar(Acao::Baixo);
    }
}

void teste_perfil_json() {
    Config::Perfil origem, copia;
    origem.brilho = 35;
    origem.iniciarBloqueado = true;
    origem.volume = 0;
    origem.wifi = true;
    origem.inatividade = 120;
    origem.tomHz = 550;
    origem.leituraMs = 1800;
    origem.passoMs = 50;
    origem.extras = R"({"tema":{"nome":"Café"}})";
    std::string texto;
    TEST_ASSERT_TRUE(Config::escrever(origem, texto));
    TEST_ASSERT_TRUE(Config::ler(texto, copia));
    TEST_ASSERT_EQUAL_INT(35, copia.brilho);
    TEST_ASSERT_TRUE(copia.iniciarBloqueado);
    TEST_ASSERT_EQUAL_INT(0, copia.volume);
    TEST_ASSERT_TRUE(copia.wifi);
    TEST_ASSERT_FALSE(copia.ble);
    TEST_ASSERT_EQUAL_INT(120, copia.inatividade);
    TEST_ASSERT_EQUAL_INT(550, copia.tomHz);
    TEST_ASSERT_EQUAL_INT(1800, copia.leituraMs);
    TEST_ASSERT_EQUAL_INT(50, copia.passoMs);
    TEST_ASSERT_EQUAL_STRING(origem.extras.c_str(), copia.extras.c_str());
}

void teste_perfil_invalido() {
    Config::Perfil p;
    const std::string base = R"({"versao":1,"padroes":{"brilho":45,"volume":20,"wifi":true,"ble":false,"inatividade":0})";
    TEST_ASSERT_TRUE(Config::ler(base + "}", p));
    TEST_ASSERT_FALSE(p.iniciarBloqueado);
    TEST_ASSERT_FALSE(Config::ler(base.substr(0, base.size()-1) + R"(,"iniciarBloqueado":"sim"}})", p));
    TEST_ASSERT_EQUAL_INT(1000, p.leituraMs);
    p.brilho = 60;
    TEST_ASSERT_FALSE(Config::ler(base, p));
    TEST_ASSERT_FALSE(Config::ler(base + "}x", p));
    TEST_ASSERT_FALSE(Config::ler(base + R"(,"extras":{"passoMs":0}})", p));
    TEST_ASSERT_FALSE(Config::ler(base + R"(,"extras":{"tomHz":"alto"}})", p));
    TEST_ASSERT_FALSE(Config::ler(base + R"(,"extras":{"leituraMs":null}})", p));
    TEST_ASSERT_FALSE(Config::ler(std::string(2049, ' '), p));
    TEST_ASSERT_FALSE(Config::ler(R"({"versao":2,"padroes":{}})", p));
    TEST_ASSERT_EQUAL_INT(60, p.brilho);
    p.inatividade = 17;
    TEST_ASSERT_FALSE(Config::valido(p));
    p.inatividade = 0;
    p.brilho = 0;
    TEST_ASSERT_FALSE(Config::valido(p));
}

void teste_extensoes() {
    using namespace Leitor;
    TEST_ASSERT_TRUE(formato("dados.JSON") == Formato::Texto);
    TEST_ASSERT_TRUE(formato("texto.md") == Formato::Texto);
    TEST_ASSERT_TRUE(formato("foto.1.JpEg") == Formato::Jpeg);
    TEST_ASSERT_TRUE(formato("foto.PNG") == Formato::Png);
    TEST_ASSERT_TRUE(formato("foto.bmp") == Formato::Bmp);
    TEST_ASSERT_TRUE(formato("a.txt.bin") == Formato::Desconhecido);
    TEST_ASSERT_TRUE(formato("semext") == Formato::Desconhecido);
}

void teste_paginas_texto() {
    using namespace Leitor;
    FILE* f = tmpfile();
    TEST_ASSERT_NOT_NULL(f);
    Pagina p;
    TEST_ASSERT_TRUE(lerPagina(f, 0, p));
    TEST_ASSERT_TRUE(p.fim);
    rewind(f);
    const std::string texto = std::string("\xef\xbb\xbf") + "Ação\r\n2\r3\n4\n5\n6\n" +
                              std::string(colunas - 1, 'x') + "ãçFim";
    fwrite(texto.data(), 1, texto.size(), f);
    TEST_ASSERT_TRUE(lerPagina(f, 0, p));
    TEST_ASSERT_FALSE(p.fim);
    TEST_ASSERT_EQUAL_STRING("Ação", p.texto[0]);
    TEST_ASSERT_EQUAL_STRING("3", p.texto[2]);
    TEST_ASSERT_EQUAL_STRING("ã", p.texto[6] + colunas - 1);
    TEST_ASSERT_EQUAL_UINT(7, p.usadas);
    TEST_ASSERT_TRUE(lerPagina(f, p.proxima, p));
    TEST_ASSERT_EQUAL_UINT(1, p.usadas);
    TEST_ASSERT_TRUE(p.fim);
    TEST_ASSERT_EQUAL_STRING("çFim", p.texto[0]);
    TEST_ASSERT_TRUE(lerPagina(f, 0, p));
    TEST_ASSERT_EQUAL_STRING("Ação", p.texto[0]);
    fclose(f);
}

void teste_limites_bmp() {
    uint8_t dados[30] = {'B', 'M'};
    dados[14] = 40;
    dados[18] = 240;
    dados[22] = 135;
    dados[28] = 24;
    TEST_ASSERT_TRUE(Leitor::bmpCompativel(dados));
    dados[19] = 4;
    TEST_ASSERT_FALSE(Leitor::bmpCompativel(dados));
    dados[19] = 0;
    dados[28] = 0;
    TEST_ASSERT_FALSE(Leitor::bmpCompativel(dados));
}

void teste_texto_binario() {
    FILE* f = tmpfile();
    TEST_ASSERT_NOT_NULL(f);
    Leitor::Pagina pagina;
    fputc(0, f);
    TEST_ASSERT_FALSE(Leitor::lerPagina(f, 0, pagina));
    rewind(f);
    fputc(0xc3, f);
    TEST_ASSERT_FALSE(Leitor::lerPagina(f, 0, pagina));
    fclose(f);
}

void teste_relogio_campos_circulares() {
    Menu::Estado menu;
    menu.aplicar(Menu::Acao::Numero5);
    TEST_ASSERT_TRUE(menu.dataHoraSelecionada());
    Menu::Sistema sistema;
    for (auto saida : {Menu::Acao::Confirmar, Menu::Acao::Voltar}) {
        sistema.abrirDataHora();
        TEST_ASSERT_TRUE(sistema.fase() == Menu::Sistema::Fase::DataHora);
        TEST_ASSERT_TRUE(sistema.aplicar(saida) == Menu::Sistema::Pedido::Nenhum);
        TEST_ASSERT_TRUE(sistema.fase() == Menu::Sistema::Fase::Fechado);
        TEST_ASSERT_TRUE(menu.dataHoraSelecionada());
    }
    tm local = {};
    local.tm_year = 124;
    local.tm_mday = 1;
    local.tm_hour = 23;
    Relogio::Edicao r(local);
    r.ajustar(1);
    TEST_ASSERT_EQUAL_INT(0, r.hora);
    r.selecionar(1);
    r.ajustar(-1);
    TEST_ASSERT_EQUAL_INT(59, r.minuto);
    r.selecionar(-1);
    r.selecionar(-1);
    TEST_ASSERT_EQUAL_INT(4, r.campo);
    r.selecionar(1);
    TEST_ASSERT_EQUAL_INT(0, r.campo);
}

void teste_relogio_calendario() {
    tm local = {};
    local.tm_year = 124;
    local.tm_mday = 31;
    local.tm_hour = 14;
    local.tm_min = 25;
    Relogio::Edicao r(local);
    r.campo = 3;
    r.ajustar(1);
    TEST_ASSERT_EQUAL_INT(29, r.dia);
    r.selecionar(1);
    r.ajustar(1);
    TEST_ASSERT_EQUAL_INT(28, r.dia);
    const auto instante = r.instante();
    const auto salvo = *localtime(&instante);
    TEST_ASSERT_EQUAL_INT(125, salvo.tm_year);
    TEST_ASSERT_EQUAL_INT(1, salvo.tm_mon);
    TEST_ASSERT_EQUAL_INT(28, salvo.tm_mday);
    TEST_ASSERT_EQUAL_INT(14, salvo.tm_hour);
    TEST_ASSERT_EQUAL_INT(25, salvo.tm_min);
    TEST_ASSERT_EQUAL_INT(0, salvo.tm_sec);
}

void teste_editor_altera_texto_e_respeita_utf8_e_crlf() {
    using Explorador::EditorTexto;
    EditorTexto editor;
    TEST_ASSERT_TRUE(editor.abrir("\xef\xbb\xbf" "á\r\nb") == EditorTexto::Leitura::Pronto);
    TEST_ASSERT_EQUAL_UINT(3, editor.cursor());
    editor.esquerda();
    editor.apagar();
    TEST_ASSERT_FALSE(editor.modificado());
    editor.direita();
    TEST_ASSERT_EQUAL_UINT(5, editor.cursor());
    TEST_ASSERT_TRUE(editor.digitar('!'));
    TEST_ASSERT_TRUE(editor.novaLinha());
    TEST_ASSERT_EQUAL_STRING("\xef\xbb\xbf" "á!\r\n\r\nb", editor.texto().c_str());
    editor.apagar();
    editor.esquerda();
    editor.apagar();
    TEST_ASSERT_EQUAL_STRING("\xef\xbb\xbf" "!\r\nb", editor.texto().c_str());
    editor.direita();
    editor.direita();
    TEST_ASSERT_EQUAL_UINT(1, editor.linha());
    editor.apagar();
    TEST_ASSERT_EQUAL_STRING("\xef\xbb\xbf" "!b", editor.texto().c_str());
}

void teste_editor_cursor_vertical_e_limite() {
    using Explorador::EditorTexto;
    EditorTexto editor;
    TEST_ASSERT_TRUE(editor.abrir("abcde\nx\náéíóú") == EditorTexto::Leitura::Pronto);
    for (unsigned i = 0; i < 4; ++i) editor.direita();
    editor.vertical(true);
    TEST_ASSERT_EQUAL_UINT(1, editor.coluna());
    editor.vertical(true);
    TEST_ASSERT_EQUAL_UINT(4, editor.coluna());
    editor.vertical(false);
    editor.vertical(false);
    TEST_ASSERT_EQUAL_UINT(4, editor.coluna());
    TEST_ASSERT_EQUAL_UINT(0, editor.linha());
    TEST_ASSERT_TRUE(editor.abrir(std::string(EditorTexto::limite, 'x')) == EditorTexto::Leitura::Pronto);
    TEST_ASSERT_FALSE(editor.digitar('a'));
    TEST_ASSERT_FALSE(editor.novaLinha());
    TEST_ASSERT_FALSE(editor.modificado());
    TEST_ASSERT_TRUE(editor.abrir(std::string(EditorTexto::limite + 1, 'x')) == EditorTexto::Leitura::Grande);
    TEST_ASSERT_TRUE(editor.abrir("\xed\xa0\x80") == EditorTexto::Leitura::Invalido);
    TEST_ASSERT_TRUE(editor.abrir("linha\r") == EditorTexto::Leitura::Invalido);
    TEST_ASSERT_TRUE(editor.abrir("") == EditorTexto::Leitura::Pronto);
    TEST_ASSERT_TRUE(editor.novaLinha());
    TEST_ASSERT_TRUE(editor.digitar('\t'));
    TEST_ASSERT_EQUAL_STRING("\n\t", editor.texto().c_str());
    editor.apagar();
    TEST_ASSERT_EQUAL_STRING("\n", editor.texto().c_str());
}

void teste_acoes_dependem_da_selecao() {
    using A = Cartao::Acoes;
    A a;
    const A::Item semSelecao[] = {A::Voltar, A::NovaPasta, A::NovoTexto, A::Colar};
    const A::Item comSelecao[] = {
        A::Voltar, A::NovaPasta, A::NovoTexto, A::Renomear, A::Copiar, A::Mover, A::Colar, A::Excluir
    };
    const auto conferirOrdem = [&a](bool selecionado, const A::Item* itens, unsigned total) {
        a.abrir(selecionado);
        TEST_ASSERT_EQUAL_UINT(total, a.quantidade());
        TEST_ASSERT_EQUAL_INT(A::NovaPasta, a.atual());
        a.mover(false);
        for (unsigned i = 0; i < total; ++i) {
            TEST_ASSERT_EQUAL_INT(itens[i], a.atual());
            a.mover(true);
        }
        TEST_ASSERT_EQUAL_INT(A::Voltar, a.atual());
        a.mover(false);
        TEST_ASSERT_EQUAL_INT(itens[total - 1], a.atual());
    };
    conferirOrdem(false, semSelecao, sizeof semSelecao / sizeof *semSelecao);
    TEST_ASSERT_FALSE(a.disponivel());
    conferirOrdem(true, comSelecao, sizeof comSelecao / sizeof *comSelecao);
    TEST_ASSERT_TRUE(a.disponivel());
    TEST_ASSERT_TRUE(Cartao::textoEditavel("nota.TXT"));
    TEST_ASSERT_TRUE(Cartao::textoEditavel("rascunho.Md"));
    for (const auto* nome : {"dados.CSV", "dados.tsv", "dados.Json", "app.ini", "app.cfg",
                             "app.conf", "app.YAML", "app.Toml", "main.lua"}) {
        TEST_ASSERT_TRUE_MESSAGE(Cartao::textoEditavel(nome), nome);
    }
    TEST_ASSERT_FALSE(Cartao::textoEditavel("script.py"));
    TEST_ASSERT_FALSE(Cartao::textoEditavel("foto.png"));
    TEST_ASSERT_FALSE(Cartao::textoEditavel("nota.txt.bak"));
}

void teste_transferencia_selecao_e_cancelamento() {
    using T = Cartao::Transferencia;
    using A = Cartao::Acoes;
    T t;
    TEST_ASSERT_FALSE(t.pendente());
    TEST_ASSERT_FALSE(A::disponivel(A::Copiar, true));
    TEST_ASSERT_FALSE(A::disponivel(A::Mover, true));
    TEST_ASSERT_TRUE(A::disponivel(A::Mover, false));
    TEST_ASSERT_FALSE(t.selecionar("/sd", "../teste", true));
    TEST_ASSERT_TRUE(t.selecionar("/sd/pasta", "arquivo.txt", true));
    TEST_ASSERT_EQUAL_STRING("/sd/pasta/arquivo.txt", t.origem);
    TEST_ASSERT_TRUE(t.afetada("/sd/pasta", "arquivo.txt"));
    TEST_ASSERT_TRUE(t.afetada("/sd", "pasta"));
    TEST_ASSERT_FALSE(t.afetada("/sd", "past"));
    TEST_ASSERT_FALSE(t.afetada("/sd/pasta", "arquivo"));
    TEST_ASSERT_FALSE(t.afetada("/sd/outra", "arquivo.txt"));
    TEST_ASSERT_EQUAL_STRING("arquivo.txt", t.nome);
    TEST_ASSERT_TRUE(A::disponivel(A::Colar, true, t.pendente()));
    t.iniciar();
    TEST_ASSERT_TRUE(t.avancar(50));
    t.cancelar();
    TEST_ASSERT_FALSE(t.avancar(T::finalizando));
    TEST_ASSERT_TRUE(t.cancelou());
    t.iniciar();
    TEST_ASSERT_TRUE(t.avancar(T::finalizando));
    t.cancelar();
    TEST_ASSERT_FALSE(t.cancelou());
    t.limpar();
    TEST_ASSERT_FALSE(A::disponivel(A::Colar, false, t.pendente()));
}

void teste_entrada_edita_sem_quebrar_utf8() {
    EntradaTexto<8> campo;
    TEST_ASSERT_TRUE(campo.iniciar("aç.txt"));
    for (int i = 0; i < 4; ++i) campo.esquerda();
    campo.esquerda();
    TEST_ASSERT_EQUAL_UINT(1, campo.cursor());
    campo.direita();
    campo.apagar();
    TEST_ASSERT_EQUAL_STRING("a.txt", campo.texto());
    TEST_ASSERT_TRUE(campo.inserir('2'));
    TEST_ASSERT_EQUAL_STRING("a2.txt", campo.texto());
    campo.inicio();
    campo.apagar();
    TEST_ASSERT_TRUE(campo.inserir('A'));
    campo.fim();
    TEST_ASSERT_TRUE(campo.inserir('!'));
    TEST_ASSERT_FALSE(campo.inserir('X'));
    TEST_ASSERT_FALSE(campo.iniciar("123456789"));
    TEST_ASSERT_EQUAL_STRING("Aa2.txt!", campo.texto());
    // Nenhum byte da senha pode sobrar no campo.
    campo.limpar();
    TEST_ASSERT_EQUAL_UINT(0, campo.cursor());
    for (int i = 0; i <= 8; ++i) TEST_ASSERT_EQUAL_INT(0, campo.texto()[i]);
}

void teste_nomes_sd() {
    Cartao::Pasta pasta;
    for (const char* nome : {"", ".", "..", "a/b", "x:y", "a*", " fim", "fim ", "fim.", "a?", "a|b"})
        TEST_ASSERT_NOT_NULL(Cartao::erroNome(nome, pasta, false));
    TEST_ASSERT_NULL(Cartao::erroNome("Teste 1.2", pasta, true));
    TEST_ASSERT_NULL(Cartao::erroNome(".oculto", pasta, false));
    pasta.nivel = 32;
    TEST_ASSERT_NOT_NULL(Cartao::erroNome("outro", pasta, true));
    TEST_ASSERT_NULL(Cartao::erroNome("notas.txt", pasta, false));
}

void teste_modulos_e_ferramentas() {
    using namespace Menu;
    Estado menu;
    menu.aplicar(Acao::Numero2);
    TEST_ASSERT_TRUE(menu.wifiSelecionado());
    menu.aplicar(Acao::Baixo);
    TEST_ASSERT_TRUE(menu.bluetoothSelecionado());
    menu.aplicar(Acao::Confirmar);
    TEST_ASSERT_TRUE(menu.emBluetooth());
    TEST_ASSERT_FALSE(menu.emUsb());
    TEST_ASSERT_EQUAL_UINT(5, menu.total());
    TEST_ASSERT_TRUE(menu.enumeracaoBleSelecionada());
    menu.aplicar(Acao::Cima);
    TEST_ASSERT_EQUAL_STRING("Voltar", menu.item(menu.linha()).nome);
    menu.aplicar(Acao::Baixo);
    TEST_ASSERT_TRUE(menu.enumeracaoBleSelecionada());
    TEST_ASSERT_FALSE(menu.tecladoBluetoothSelecionado());
    TEST_ASSERT_EQUAL_STRING("Enumerar", menu.item(menu.linha()).nome);
    menu.aplicar(Acao::Baixo);
    TEST_ASSERT_TRUE(menu.tecladoBluetoothSelecionado());
    TEST_ASSERT_FALSE(menu.tecladoUsbSelecionado());
    TEST_ASSERT_EQUAL_STRING("Teclado", menu.item(menu.linha()).nome);
    menu.aplicar(Acao::Baixo);
    TEST_ASSERT_TRUE(menu.badBleSelecionado());
    TEST_ASSERT_FALSE(menu.badUsbSelecionado());
    TEST_ASSERT_EQUAL_STRING("BadBLE", menu.item(menu.linha()).nome);
    menu.aplicar(Acao::Baixo);
    TEST_ASSERT_TRUE(menu.spamBleSelecionado());
    TEST_ASSERT_EQUAL_STRING("SpamBLE", menu.item(menu.linha()).nome);
    TEST_ASSERT_FALSE(menu.aplicar(Acao::Confirmar));
    menu.aplicar(Acao::Voltar);
    TEST_ASSERT_TRUE(menu.bluetoothSelecionado());
    menu.aplicar(Acao::Cima);
    menu.aplicar(Acao::Cima);
    menu.aplicar(Acao::Cima);
    TEST_ASSERT_EQUAL_STRING("Periféricos externos", menu.item(menu.linha()).nome);
    menu.aplicar(Acao::Cima);
    TEST_ASSERT_EQUAL_STRING("GPIO / Expansão", menu.item(menu.linha()).nome);
    menu.aplicar(Acao::Cima);
    TEST_ASSERT_EQUAL_STRING("USB", menu.item(menu.linha()).nome);
    TEST_ASSERT_TRUE(menu.usbSelecionado());
    menu.aplicar(Acao::Confirmar);
    TEST_ASSERT_TRUE(menu.emUsb());
    TEST_ASSERT_EQUAL_UINT(4, menu.total());
    TEST_ASSERT_TRUE(menu.transferenciasSelecionada());
    menu.aplicar(Acao::Cima);
    TEST_ASSERT_EQUAL_STRING("Voltar", menu.item(menu.linha()).nome);
    menu.aplicar(Acao::Baixo);
    TEST_ASSERT_TRUE(menu.transferenciasSelecionada());
    TEST_ASSERT_EQUAL_STRING("Transferências", menu.item(menu.linha()).nome);
    menu.aplicar(Acao::Baixo);
    TEST_ASSERT_TRUE(menu.tecladoUsbSelecionado());
    TEST_ASSERT_FALSE(menu.badUsbSelecionado());
    TEST_ASSERT_EQUAL_STRING("Teclado", menu.item(menu.linha()).nome);
    menu.aplicar(Acao::Baixo);
    TEST_ASSERT_TRUE(menu.badUsbSelecionado());
    menu.aplicar(Acao::Voltar);
    TEST_ASSERT_TRUE(menu.usbSelecionado());
    menu.aplicar(Acao::Confirmar);
    menu.aplicar(Acao::Cima);
    menu.aplicar(Acao::Confirmar);
    TEST_ASSERT_TRUE(menu.usbSelecionado());
    menu.aplicar(Acao::Voltar);
    menu.aplicar(Acao::Numero3);
    TEST_ASSERT_TRUE(menu.relogioSelecionado());
    menu.aplicar(Acao::Cima);
    const char* ferramentas[] = {"Voltar", "Relógio", "Reprodutor de áudio", "Gravador", "Diagnóstico"};
    for (auto nome : ferramentas) {
        TEST_ASSERT_EQUAL_STRING(nome, menu.item(menu.linha()).nome);
        TEST_ASSERT_EQUAL(!strcmp(nome, "Relógio"), menu.relogioSelecionado());
        TEST_ASSERT_EQUAL(!strcmp(nome, "Gravador"), menu.gravadorSelecionado());
        TEST_ASSERT_EQUAL(!strcmp(nome, "Reprodutor de áudio"), menu.reprodutorSelecionado());
        TEST_ASSERT_EQUAL(!strcmp(nome, "Diagnóstico"), menu.diagnosticoSelecionado());
        menu.aplicar(Acao::Baixo);
    }
    TEST_ASSERT_EQUAL_UINT(0, menu.linha());
}

void teste_diagnostico_navegacao_e_consulta() {
    using Menu::Acao;
    using namespace Diagnostico;
    Menu::Estado menu;
    menu.aplicar(Acao::Numero3);
    menu.aplicar(Acao::Cima);
    menu.aplicar(Acao::Cima);
    TEST_ASSERT_TRUE(menu.diagnosticoSelecionado());
    Estado d;
    d.abrir();
    TEST_ASSERT_EQUAL_INT(Teclado, d.item);
    d.aplicar(Acao::Cima);
    TEST_ASSERT_EQUAL_INT(Radios, d.item);
    d.aplicar(Acao::Direita);
    TEST_ASSERT_EQUAL_INT(Armazenamento, d.item);
    TEST_ASSERT_TRUE(d.aplicar(Acao::Confirmar) == AcaoTeste::Consultar);
    TEST_ASSERT_TRUE(d.aplicar(Acao::Confirmar, true) == AcaoTeste::Nenhuma);
    TEST_ASSERT_TRUE(d.aplicar(Acao::Voltar, true) == AcaoTeste::Nenhuma);
    TEST_ASSERT_TRUE(d.aberto);
    TEST_ASSERT_FALSE(d.detalhe);
    d.aplicar(Acao::Baixo);
    TEST_ASSERT_EQUAL_INT(Tela, d.item);
    d.aplicar(Acao::Esquerda);
    TEST_ASSERT_EQUAL_INT(Teclado, d.item);
    d.aplicar(Acao::Voltar);
    TEST_ASSERT_FALSE(d.aberto);
    TEST_ASSERT_TRUE(menu.diagnosticoSelecionado());
}

void teste_diagnostico_teclado() {
    using namespace Diagnostico;
    Estado d;
    d.abrir();
    d.item = Teclado;
    d.aplicar(Menu::Acao::Confirmar);
    const uint64_t enter = uint64_t(1) << 41;
    const uint64_t espaco = uint64_t(1) << 55;
    TEST_ASSERT_FALSE(d.teclado(enter));
    TEST_ASSERT_FALSE(d.teclado(0));
    TEST_ASSERT_TRUE(d.teclado(enter | espaco));
    TEST_ASSERT_FALSE(d.teclado(enter | espaco));
    TEST_ASSERT_TRUE(d.teclado(1));
    TEST_ASSERT_TRUE(d.vistas == (enter | espaco));
    TEST_ASSERT_TRUE(d.pressionadas == 0);
    d.aplicar(Menu::Acao::Voltar);
    d.aplicar(Menu::Acao::Confirmar);
    TEST_ASSERT_TRUE(d.vistas == 0);
}

void teste_diagnostico_cores_som_e_led() {
    using namespace Diagnostico;
    using Menu::Acao;
    Estado d;
    d.abrir();
    d.item = Tela;
    d.aplicar(Acao::Confirmar);
    d.aplicar(Acao::Esquerda);
    TEST_ASSERT_EQUAL_UINT(6, d.cor);
    d.aplicar(Acao::Direita);
    TEST_ASSERT_EQUAL_UINT(0, d.cor);
    d.aplicar(Acao::Confirmar);
    TEST_ASSERT_EQUAL_UINT(1, d.cor);
    d.aplicar(Acao::Voltar);
    TEST_ASSERT_EQUAL_INT(Tela, d.item);
    d.item = Audio;
    TEST_ASSERT_TRUE(d.aplicar(Acao::Confirmar) == AcaoTeste::Som);
    TEST_ASSERT_FALSE(d.detalhe);
    d.aplicar(Acao::Direita);
    TEST_ASSERT_EQUAL_INT(Bateria, d.item);
    TEST_ASSERT_TRUE(d.aplicar(Acao::Confirmar) == AcaoTeste::Nenhuma);
}

void teste_simulacao_local() {
    TEST_ASSERT_TRUE(Simulacao::aceita("demo.TXT"));
    TEST_ASSERT_TRUE(Simulacao::aceita("demo.duck"));
    TEST_ASSERT_TRUE(Simulacao::aceita("demo.Ducky"));
    TEST_ASSERT_FALSE(Simulacao::aceita("demo.txt.png"));
    TEST_ASSERT_FALSE(Simulacao::aceita("demo"));
    Simulacao::Destaque d;
    TEST_ASSERT_FALSE(d.avancar(1000));
    d.iniciar(1000);
    TEST_ASSERT_FALSE(d.avancar(1899));
    TEST_ASSERT_TRUE(d.avancar(1900));
    TEST_ASSERT_EQUAL_UINT(1, d.linha);
    d.iniciar(2000);
    TEST_ASSERT_EQUAL_UINT(0, d.linha);
}

void teste_gravador() {
    int16_t sinal[Captura::bloco] = {};
    Captura::Espectro espectro;
    espectro.analisar(sinal);
    for (auto v : espectro.barras) TEST_ASSERT_EQUAL_UINT(0, v);
    for (unsigned i = 0; i < Captura::bloco; ++i)
        sinal[i] = int16_t(12000 * sinf(6.2831853f * i * 1000 / Captura::hz));
    espectro.analisar(sinal);
    for (unsigned i = 0; i < Captura::bandas; ++i)
        if (i != 3) TEST_ASSERT_TRUE(espectro.barras[3] > espectro.barras[i]);

    FILE* f = tmpfile();
    TEST_ASSERT_NOT_NULL(f);
    const int fd = fileno(f);
    TEST_ASSERT_TRUE(Captura::cabecalho(fd, 0));
    TEST_ASSERT_EQUAL_UINT(sizeof sinal, write(fd, sinal, sizeof sinal));
    TEST_ASSERT_TRUE(Captura::cabecalho(fd, sizeof sinal));
    rewind(f);
    Wav::Faixa faixa{};
    TEST_ASSERT_TRUE(Wav::ler(f, faixa));
    TEST_ASSERT_EQUAL_UINT(16000, faixa.hz);
    TEST_ASSERT_EQUAL_UINT(1, faixa.canais);
    TEST_ASSERT_EQUAL_UINT(16, faixa.bits);
    TEST_ASSERT_EQUAL_UINT(sizeof sinal, faixa.bytes);
    fclose(f);
}

void teste_raiz_audio() {
    auto pasta = Cartao::Pasta::audio();
    TEST_ASSERT_FALSE(pasta.subir());
    pasta.linha = 3;
    TEST_ASSERT_TRUE(pasta.entrar("Album"));
    TEST_ASSERT_EQUAL_STRING("/sd/audio/Album", pasta.caminho);
    TEST_ASSERT_TRUE(pasta.subir());
    TEST_ASSERT_EQUAL_UINT(3, pasta.linha);
    TEST_ASSERT_FALSE(pasta.subir());
    TEST_ASSERT_EQUAL_STRING("/sd/audio", pasta.caminho);
    TEST_ASSERT_EQUAL_STRING("/sd", Cartao::Pasta{}.caminho);
}

void teste_leitura_mp3() {
    TEST_ASSERT_TRUE(Mp3::aceita("som.Mp3"));
    TEST_ASSERT_FALSE(Mp3::aceita("som.mp3.txt"));
    FILE* f = tmpfile();
    TEST_ASSERT_NOT_NULL(f);
    unsigned hz = 0, canais = 0;
    uint64_t total = 0;
    // Três quadros MPEG-1 Layer III de silêncio, 128 kbps, 44,1 kHz.
    uint8_t quadro[417] = {0xff, 0xfb, 0x90, 0x00};
    for (int i = 0; i < 3; ++i) fwrite(quadro, 1, sizeof quadro, f);
    rewind(f);
    TEST_ASSERT_TRUE(Mp3::abrir(f, hz, canais, total));
    TEST_ASSERT_EQUAL_UINT(44100, hz);
    TEST_ASSERT_EQUAL_UINT(2, canais);
    int16_t pcm[2304];
    for (int i = 0; i < 3; ++i) {
        TEST_ASSERT_EQUAL_UINT(1152, Mp3::ler(pcm, 1152));
        TEST_ASSERT_EQUAL_INT(0, pcm[0]);
    }
    TEST_ASSERT_EQUAL_UINT(0, Mp3::ler(pcm, 1152));
    TEST_ASSERT_EQUAL_UINT(100, Mp3::progresso());
    Mp3::fechar();
    fclose(f);

    f = tmpfile();
    TEST_ASSERT_NOT_NULL(f);
    fputs("arquivo inválido", f);
    rewind(f);
    TEST_ASSERT_FALSE(Mp3::abrir(f, hz, canais, total));
    fclose(f);
}

void teste_leitura_wav() {
    TEST_ASSERT_TRUE(Wav::aceita("som.WaV"));
    TEST_ASSERT_FALSE(Wav::aceita("som.wav.txt"));
    uint8_t dados[] = {
        'R','I','F','F',50,0,0,0,'W','A','V','E',
        'J','U','N','K',1,0,0,0,1,0,
        'f','m','t',' ',16,0,0,0,1,0,2,0,0x44,0xac,0,0,
        0x10,0xb1,2,0,4,0,16,0,'d','a','t','a',4,0,0,0,42,0,0,0
    };
    FILE* f = tmpfile();
    TEST_ASSERT_NOT_NULL(f);
    Wav::Faixa faixa{};
    auto ler = [&]() {
        rewind(f);
        fwrite(dados, 1, sizeof dados, f);
        return Wav::ler(f, faixa);
    };
    TEST_ASSERT_TRUE(ler());
    TEST_ASSERT_EQUAL_UINT(44100, faixa.hz);
    TEST_ASSERT_EQUAL_UINT(4, faixa.bytes);
    TEST_ASSERT_EQUAL_INT(42, fgetc(f));
    dados[50] = 8;
    TEST_ASSERT_FALSE(ler());
    dados[50] = 4;
    dados[30] = 3;
    TEST_ASSERT_FALSE(ler());
    dados[30] = 1;
    dados[32] = 1;
    dados[38] = 0x44; dados[39] = 0xac; dados[40] = 0;
    dados[42] = 1; dados[44] = 8;
    TEST_ASSERT_TRUE(ler());
    TEST_ASSERT_EQUAL_UINT(1, faixa.quadro());
    fclose(f);
}

void teste_teclado_sessao() {
    using namespace TecladoHid;
    for (auto modo : {Modo::Usb, Modo::Bluetooth}) {
        Sessao s;
        TEST_ASSERT_FALSE(s.conectar(true));
        s.abrir(modo, true);
        TEST_ASSERT_TRUE(s.conectar(true));
        TEST_ASSERT_TRUE(s.estado == Estado::AguardandoSoltar);
        unsigned envios = 0;
        auto enviar = [&](const Relatorio& r) { return ++envios > 1 && r == Relatorio{}; };
        TEST_ASSERT_FALSE(s.ativar(true, enviar));
        TEST_ASSERT_EQUAL_UINT(0, envios);
        TEST_ASSERT_FALSE(s.ativar(false, enviar));
        TEST_ASSERT_TRUE(s.ativar(false, enviar));
        TEST_ASSERT_FALSE(s.ativar(false, enviar));
        TEST_ASSERT_EQUAL_UINT(2, envios);
        TEST_ASSERT_FALSE(s.conectar(true));
        const uint8_t teclas[] = {0x36, 0x38, 0x33, 0x37, 0x35, 4, 5};
        const Relatorio esperado = {3, 0, 0x50, 0x4f, 0x52, 0x51, 0x29, 4};
        s.anterior = s.ler(3, true, teclas, sizeof teclas);
        TEST_ASSERT_TRUE(s.anterior == esperado);
        TEST_ASSERT_TRUE(s.ler(3, false, teclas, sizeof teclas) == esperado);
        TEST_ASSERT_TRUE(s.ler(0, false, nullptr, 0) == Relatorio{});
        TEST_ASSERT_EQUAL_UINT8(0x36, s.ler(0, false, teclas, 1)[2]);
        TEST_ASSERT_TRUE(s.conectar(false));
        TEST_ASSERT_TRUE(s.anterior == Relatorio{});
        TEST_ASSERT_TRUE(s.conectar(true));
        TEST_ASSERT_TRUE(s.estado == Estado::AguardandoSoltar);
    }
    Sessao s;
    s.abrir(Modo::Bluetooth, false);
    TEST_ASSERT_FALSE(s.conectar(true));
    TEST_ASSERT_TRUE(s.estado == Estado::Falha);
}

void teste_teclado_suspende_e_aguarda_soltar() {
    using namespace TecladoHid;
    Sessao sessao;
    sessao.abrir(Modo::Bluetooth, true);
    sessao.conectar(true);
    auto enviar = [](const Relatorio& relatorio) { return relatorio == Relatorio{}; };
    TEST_ASSERT_TRUE(sessao.ativar(false, enviar));
    const uint8_t tecla = 0x36;
    sessao.anterior = sessao.ler(0, true, &tecla, 1);
    TEST_ASSERT_FALSE(sessao.suspender([](const Relatorio&) { return false; }));
    TEST_ASSERT_TRUE(sessao.estado == Estado::Ativo);
    TEST_ASSERT_TRUE(sessao.suspender(enviar));
    TEST_ASSERT_TRUE(sessao.estado == Estado::AguardandoSoltar);
    TEST_ASSERT_TRUE(sessao.anterior == Relatorio{});
    TEST_ASSERT_FALSE(sessao.ativar(true, enviar));
    TEST_ASSERT_TRUE(sessao.ativar(false, enviar));
    TEST_ASSERT_EQUAL_UINT8(tecla, sessao.ler(0, false, &tecla, 1)[2]);
}

void teste_codigo_pareamento() {
    TecladoHid::CodigoPareamento codigo;
    TEST_ASSERT_FALSE(codigo.apagar());
    TEST_ASSERT_FALSE(codigo.digitar('a'));
    for (char tecla : {'0', '0', '4', '2', '0'}) TEST_ASSERT_TRUE(codigo.digitar(tecla));
    TEST_ASSERT_FALSE(codigo.completo());
    TEST_ASSERT_TRUE(codigo.apagar());
    TEST_ASSERT_EQUAL_UINT(4, codigo.quantidade());
    TEST_ASSERT_TRUE(codigo.digitar('1'));
    TEST_ASSERT_TRUE(codigo.digitar('9'));
    TEST_ASSERT_TRUE(codigo.completo());
    TEST_ASSERT_FALSE(codigo.digitar('8'));
    TEST_ASSERT_EQUAL_UINT32(4219, codigo.valor());
}

static void teste_rolagem_parcial() {
    Rolagem::Rotulo r;
    TEST_ASSERT_TRUE(r.parado());
    r.preparar(100, -15);
    TEST_ASSERT_TRUE(r.mudou(100, 20));
    TEST_ASSERT_EQUAL_INT(-7, r.deslocamentoX());
    TEST_ASSERT_TRUE(r.parado());
    TEST_ASSERT_FALSE(r.mudou(500, 20));

    const uint32_t inicio = UINT32_MAX - 500;
    r.preparar(inicio, 20);
    TEST_ASSERT_TRUE(r.mudou(inicio, 20));
    TEST_ASSERT_FALSE(r.mudou(inicio + 1200, 20));
    TEST_ASSERT_TRUE(r.mudou(inicio + 1300, 20));
    TEST_ASSERT_EQUAL_INT(5, r.deslocamentoX());
    TEST_ASSERT_FALSE(r.mudou(inicio + 1319, 20));
    r.preparar(inicio, 20);
    TEST_ASSERT_TRUE(r.mudou(inicio + 1319, 20));
    r.parar();
    TEST_ASSERT_TRUE(r.parado());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(teste_metricas_custo);
    RUN_TEST(teste_metricas_aninhadas);
    RUN_TEST(teste_metricas_janela_e_estouro);
    RUN_TEST(TesteQuebraTexto::quebra_por_palavra_ou_caractere);
    RUN_TEST(TesteQuebraTexto::quebra_respeita_utf8_e_linhas);
    RUN_TEST(teste_layout_regioes);
    RUN_TEST(teste_layout_mudanca_de_foco);
    RUN_TEST(teste_sd_indicador);
    RUN_TEST(teste_sd_montagem_e_cancelamento);
    RUN_TEST(teste_sd_proteger_escritas);
    RUN_TEST(teste_explorador_retorno);
    RUN_TEST(teste_explorador_paginacao);
    RUN_TEST(teste_explorador_modos);
    RUN_TEST(teste_explorador_previa);
    RUN_TEST(teste_explorador_telas);
    RUN_TEST(teste_rolagem_parcial);
    RUN_TEST(teste_icones);
    RUN_TEST(teste_barras);
    RUN_TEST(teste_teclado_sessao);
    RUN_TEST(teste_teclado_suspende_e_aguarda_soltar);
    RUN_TEST(teste_codigo_pareamento);
    RUN_TEST(teste_gravador);
    RUN_TEST(teste_raiz_audio);
    RUN_TEST(teste_leitura_mp3);
    RUN_TEST(teste_leitura_wav);
    RUN_TEST(teste_simulacao_local);
    RUN_TEST(teste_modulos_e_ferramentas);
    RUN_TEST(teste_diagnostico_navegacao_e_consulta);
    RUN_TEST(teste_diagnostico_teclado);
    RUN_TEST(teste_diagnostico_cores_som_e_led);
    RUN_TEST(teste_editor_altera_texto_e_respeita_utf8_e_crlf);
    RUN_TEST(teste_editor_cursor_vertical_e_limite);
    RUN_TEST(teste_acoes_dependem_da_selecao);
    RUN_TEST(teste_transferencia_selecao_e_cancelamento);
    RUN_TEST(teste_entrada_edita_sem_quebrar_utf8);
    RUN_TEST(teste_nomes_sd);
    RUN_TEST(teste_relogio_campos_circulares);
    RUN_TEST(teste_relogio_calendario);
    RUN_TEST(teste_extensoes);
    RUN_TEST(teste_limites_bmp);
    RUN_TEST(teste_paginas_texto);
    RUN_TEST(teste_texto_binario);
    RUN_TEST(teste_sistema_sd);
    RUN_TEST(teste_formatacao_somente_em_armazenamento);
    RUN_TEST(teste_perfil_json);
    RUN_TEST(teste_perfil_invalido);
    RUN_TEST(teste_sd_ordem_alfabetica);
    RUN_TEST(teste_atalhos_numericos);
    RUN_TEST(teste_confirmacao_sd);
    RUN_TEST(teste_rodape_sd);
    RUN_TEST(teste_interno_selecao);
    RUN_TEST(teste_espaco);
    RUN_TEST(teste_sd_selecao);
    RUN_TEST(teste_sd_retorno);
    RUN_TEST(teste_sd_limites);
    RUN_TEST(teste_tela_notificacao);
    RUN_TEST(teste_consultar_bateria);
    RUN_TEST(teste_sistema_confirmacoes);
    RUN_TEST(teste_sistema_erro_e_retorno);
    RUN_TEST(teste_sobre_preserva_foco);
    RUN_TEST(teste_listas_circulares);
    RUN_TEST(teste_carrossel_circular);
    RUN_TEST(teste_transicao_do_carrossel);
    RUN_TEST(teste_transicao_circular_e_interrompida);
    RUN_TEST(teste_ritmo_do_icone);
    RUN_TEST(teste_icones_das_categorias);
    RUN_TEST(teste_mistura_de_cores);
    RUN_TEST(teste_enter_abre_e_volta_em_cada_categoria);
    RUN_TEST(teste_atalho_voltar_preserva_categoria);
    RUN_TEST(teste_voltar_na_raiz_preserva_selecao);
    RUN_TEST(teste_voltar_restaura_selecao_anterior);
    RUN_TEST(teste_pilha_cheia_preserva_selecao);
    return UNITY_END();
}
