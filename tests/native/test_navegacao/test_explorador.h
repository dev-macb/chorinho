#pragma once
#include <core/armazenamento/NavegacaoExplorador.h>
#include <unity.h>
#include <initializer_list>

static void teste_explorador_retorno() {
    using namespace Explorador;
    Cartao::Pasta pasta;
    for (auto acao : {Acao::Voltar, Acao::Confirmar}) {
        TEST_ASSERT_TRUE(navegarLista(Modo::Arquivos, acao, pasta, false, false, false) == Comando::Resumo);
        TEST_ASSERT_TRUE(navegarLista(Modo::Audio, acao, pasta, false, false, false) == Comando::Fechar);
        TEST_ASSERT_TRUE(navegarLista(Modo::Scripts, acao, pasta, false, false, false) == Comando::Fechar);
    }
    pasta.linha = 5;
    TEST_ASSERT_TRUE(pasta.entrar("album"));
    TEST_ASSERT_TRUE(navegarLista(Modo::Audio, Acao::Voltar, pasta, false, false, false) == Comando::Subir);
    TEST_ASSERT_TRUE(navegarLista(Modo::Arquivos, Acao::Confirmar, pasta, false, false, false) == Comando::Subir);
    TEST_ASSERT_TRUE(pasta.subir());
    TEST_ASSERT_EQUAL_UINT(5, pasta.linha);
}

static void teste_explorador_paginacao() {
    using namespace Explorador;
    Cartao::Pasta pasta;
    auto mover = [&](Acao acao, bool mais) {
        return navegarLista(Modo::Arquivos, acao, pasta, mais, false, false);
    };
    TEST_ASSERT_TRUE(mover(Acao::Cima, true) == Comando::Mover);
    pasta.linha = Cartao::porPagina - 1;
    TEST_ASSERT_TRUE(mover(Acao::Baixo, false) == Comando::Mover);
    TEST_ASSERT_TRUE(mover(Acao::Baixo, true) == Comando::MudarPagina);
    ++pasta.linha;
    TEST_ASSERT_TRUE(mover(Acao::Cima, false) == Comando::MudarPagina);
    TEST_ASSERT_TRUE(mover(Acao::Confirmar, false) == Comando::VerArquivo);
}

static void teste_explorador_modos() {
    using namespace Explorador;
    Cartao::Pasta pasta;
    pasta.linha = 1;
    auto abrir = [&](Modo modo, bool diretorio) {
        return navegarLista(modo, Acao::Confirmar, pasta, false, diretorio, false);
    };
    TEST_ASSERT_TRUE(abrir(Modo::Arquivos, true) == Comando::Entrar);
    TEST_ASSERT_TRUE(abrir(Modo::Audio, true) == Comando::Entrar);
    TEST_ASSERT_TRUE(abrir(Modo::Audio, false) == Comando::Reproduzir);
    TEST_ASSERT_TRUE(abrir(Modo::Scripts, false) == Comando::VerScript);
    for (auto modo : {Modo::Audio, Modo::Scripts})
        TEST_ASSERT_TRUE(navegarLista(modo, Acao::Acoes, pasta, false, false, false) == Comando::Ignorar);
    TEST_ASSERT_TRUE(navegarLista(Modo::Arquivos, Acao::Acoes, pasta, false, false, false) == Comando::AbrirAcoes);
    TEST_ASSERT_TRUE(navegarLista(Modo::Arquivos, Acao::LimparTransferencia, pasta, false, false, false) == Comando::Ignorar);
    TEST_ASSERT_TRUE(navegarLista(Modo::Arquivos, Acao::LimparTransferencia, pasta, false, false, true) == Comando::LimparTransferencia);
}

static void teste_explorador_previa() {
    using namespace Explorador;
    TEST_ASSERT_TRUE(navegarPrevia(Modo::Arquivos, Acao::Voltar, false) == Previa::Arquivo);
    TEST_ASSERT_TRUE(navegarPrevia(Modo::Arquivos, Acao::Confirmar, false) == Previa::Arquivo);
    TEST_ASSERT_TRUE(navegarPrevia(Modo::Arquivos, Acao::Cima, false) == Previa::Anterior);
    TEST_ASSERT_TRUE(navegarPrevia(Modo::Arquivos, Acao::Direita, false) == Previa::Proxima);
    TEST_ASSERT_TRUE(navegarPrevia(Modo::Scripts, Acao::Confirmar, false) == Previa::Iniciar);
    TEST_ASSERT_TRUE(navegarPrevia(Modo::Scripts, Acao::Voltar, true) == Previa::Parar);
    TEST_ASSERT_TRUE(navegarPrevia(Modo::Scripts, Acao::Baixo, true) == Previa::Ignorar);
    TEST_ASSERT_TRUE(navegarPrevia(Modo::Scripts, Acao::Voltar, false) == Previa::Lista);
}

static void teste_explorador_telas() {
    using namespace Explorador;
    TEST_ASSERT_TRUE(navegarTela(Tela::Resumo, Acao::Confirmar) == Destino::Listar);
    TEST_ASSERT_TRUE(navegarTela(Tela::Erro, Acao::Confirmar) == Destino::Reabrir);
    TEST_ASSERT_TRUE(navegarTela(Tela::Interno, Acao::Voltar) == Destino::FecharInterno);
    TEST_ASSERT_TRUE(navegarTela(Tela::ErroFormato, Acao::Voltar) == Destino::FecharCartao);
    TEST_ASSERT_TRUE(navegarTela(Tela::AvisoTransferencia, Acao::Confirmar) == Destino::Lista);
    TEST_ASSERT_TRUE(navegarTela(Tela::Audio, Acao::Voltar) == Destino::PararAudio);
    TEST_ASSERT_TRUE(navegarTela(Tela::Audio, Acao::Confirmar) == Destino::AlternarAudio);
    TEST_ASSERT_TRUE(navegarTela(Tela::Arquivo, Acao::Confirmar, true) == Destino::AbrirPrevia);
    TEST_ASSERT_TRUE(navegarTela(Tela::Arquivo, Acao::Confirmar, false) == Destino::Lista);
    TEST_ASSERT_TRUE(navegarTela(Tela::Arquivo, Acao::Direita) == Destino::TrechoSeguinte);
    TEST_ASSERT_TRUE(navegarTela(Tela::Arquivo, Acao::Editar, true, true) == Destino::AbrirEditor);
    TEST_ASSERT_TRUE(navegarTela(Tela::Arquivo, Acao::Editar, true, false) == Destino::Ignorar);
    TEST_ASSERT_TRUE(navegarTela(Tela::Lista, Acao::Editar) == Destino::Ignorar);
    for (auto tela : {Tela::ConfirmarExclusao, Tela::ConfirmarFormato, Tela::Lendo, Tela::Nome})
        TEST_ASSERT_TRUE(navegarTela(tela, Acao::Confirmar) == Destino::Ignorar);
}
