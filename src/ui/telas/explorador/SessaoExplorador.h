#pragma once
#include "VistaExplorador.h"
#include "services/armazenamento/TarefaSD.h"
#include <core/armazenamento/ControleSD.h>
#include <core/armazenamento/EditorTexto.h>

namespace Explorador {
    class SessaoExplorador {
        using Acao = Menu::Acao;
        using Operacao = Cartao::Operacao;

        static SessaoExplorador instancia;
        Cartao::Acoes acoes;
        Cartao::Transferencia transferencia;
        Menu::CampoTexto<255> campo;
        const char* avisoExclusao = nullptr;
        const char* avisoNome = nullptr;
        Interno::Consulta interno;
        Tela tela = Tela::Fechada;
        Modo modo = Modo::Arquivos;
        bool afetaOrigem = false;
        uint32_t consulta;
        Cartao::Metadados arquivo;
        EditorTexto editor;
        std::string caminhoEditor, originalEditor;
        const char* avisoEditor = nullptr;
        const char* avisoSalvarTexto = nullptr;
        enum class SaidaEditor { Continuar, Salvar, Descartar, Total };
        SaidaEditor saidaEditor = SaidaEditor::Continuar;
        uint64_t teclasEditor = 0;
        bool confirmarSaidaEditor = false;
        bool limiteEditor = false;
        unsigned paginaNome;
        Cartao::Confirmacao confirmacao;
        uint32_t inicioDica;
        bool mostrarLeiturasScripts;

        Cartao::TarefaSD tarefa;
        Tela destinoLeitura;

        Vista vista() const;
        void falha();
        bool iniciarLeitura(bool (*executar)(), Tela destino, Operacao op = Operacao::Ler);
        bool atualizarLeitura(bool visivel);
        void concluirLeitura(Operacao op);
        void cancelarLeitura();

        static bool colar();
        static bool excluir();
        static bool gravarNome();
        static bool carregarTexto();
        static bool salvarTexto();
        void fecharEditor();
        void desenharEditor() const;
        bool editarTexto();
        bool iniciarColagem();
        void editarNome(const char* nome, bool arquivo);
        bool tratarAcoes(Acao acao);
        bool tratarConfirmacao(Acao acao);
        bool tratarLista(Acao acao);
        bool tratarPrevia(Acao acao);

    public:
        static SessaoExplorador& atual() { return instancia; }

        bool aberto() const;
        void abrir();
        void abrirAudio();
        void abrirScripts(bool mostrarLeituras);
        void abrirFormatacao();
        void abrirInterno();
        bool editando() const;
        bool editar();
        bool verificar(bool visivel);
        bool tratar(Acao acao);
        void desenhar() const;
    };
}
