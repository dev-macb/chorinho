#include "SessaoExplorador.h"
#include "services/armazenamento/ArquivoSeguro.h"
#include "ui/componentes/Lista.h"

namespace Explorador {
    using namespace Menu;

    bool SessaoExplorador::carregarTexto() {
        auto& sessao = instancia;
        sessao.editor = {};
        sessao.avisoEditor = nullptr;
        sessao.caminhoEditor.clear();
        sessao.originalEditor.clear();
        if (!Cartao::mesmoVolume(Cartao::Uso::Explorador)) return false;
        std::string texto;
        using LeituraArquivo = ArquivoSeguro::Leitura;
        const auto leitura = Cartao::caminhoSelecionado(sessao.caminhoEditor) ?
            ArquivoSeguro::lerArquivo(sessao.caminhoEditor, EditorTexto::limite, texto) :
            LeituraArquivo::Invalido;
        if (leitura == LeituraArquivo::Grande) sessao.avisoEditor = "Arquivo acima de 8 KiB";
        else if (leitura != LeituraArquivo::Lido) {
            sessao.avisoEditor = "Não foi possível abrir";
            return Cartao::presente();
        } else if (sessao.editor.abrir(std::move(texto)) != EditorTexto::Leitura::Pronto)
            sessao.avisoEditor = "Texto UTF-8 inválido";
        else sessao.originalEditor = sessao.editor.texto();
        return true;
    }

    bool SessaoExplorador::salvarTexto() {
        auto& sessao = instancia;
        using R = ArquivoSeguro::Substituicao;
        const auto mesmoCartao = [] { return Cartao::mesmoVolume(Cartao::Uso::Explorador); };
        switch (ArquivoSeguro::substituir(sessao.caminhoEditor, sessao.originalEditor,
                                          sessao.editor.texto(), mesmoCartao)) {
            case R::Salvo:
                sessao.avisoSalvarTexto = nullptr;
                sessao.arquivo = {sessao.editor.texto().size(), 0};
                Cartao::metadados(sessao.arquivo);
                return true;
            case R::Cartao: sessao.avisoSalvarTexto = "Reinsira o cartão original"; break;
            case R::Conflito: sessao.avisoSalvarTexto = "Arquivo alterado ou cópia em uso"; break;
            case R::Falha: sessao.avisoSalvarTexto = "Falha ao salvar no cartão"; break;
            case R::Recuperar: sessao.avisoSalvarTexto = "Original na cópia .bak"; break;
        }
        return false;
    }

    void SessaoExplorador::fecharEditor() {
        editor = {};
        std::string{}.swap(originalEditor);
        caminhoEditor.clear();
        tela = Tela::Arquivo;
    }

    bool SessaoExplorador::editarTexto() {
        const auto mapa = Entrada::mapa();
        const auto novas = mapa & ~teclasEditor;
        teclasEditor = mapa;
        if (!novas) return false;

        const bool fn = Entrada::estado().fn;
        bool mudou = false;
        for (unsigned i = 0, total = Entrada::quantidade(); i < total; ++i) {
            const auto tecla = Entrada::tecla(i);
            if (!(tecla.mascara & novas)) continue;
            const bool escape = tecla.base == '`';
            if (confirmarSaidaEditor) {
                if (escape) confirmarSaidaEditor = false;
                else if (tecla.base == ';' || tecla.base == ',') {
                    const unsigned total = unsigned(SaidaEditor::Total);
                    saidaEditor = SaidaEditor((unsigned(saidaEditor) + total - 1) % total);
                } else if (tecla.base == '.' || tecla.base == '/') {
                    saidaEditor = SaidaEditor((unsigned(saidaEditor) + 1) % unsigned(SaidaEditor::Total));
                } else if (tecla.base == Entrada::Enter) {
                    confirmarSaidaEditor = false;
                    if (saidaEditor == SaidaEditor::Salvar)
                        return iniciarLeitura(salvarTexto, Tela::Arquivo, Operacao::SalvarTexto);
                    if (saidaEditor == SaidaEditor::Descartar) fecharEditor();
                } else continue;
                return true;
            }
            if (escape && (fn || avisoEditor)) {
                if (editor.modificado()) {
                    saidaEditor = SaidaEditor::Continuar;
                    confirmarSaidaEditor = true;
                } else fecharEditor();
                return true;
            }
            if (avisoEditor) continue;
            if (tecla.base == Entrada::Enter) limiteEditor = !editor.novaLinha();
            else if (tecla.base == Entrada::Backspace) {
                editor.apagar();
                limiteEditor = false;
            } else if (fn) {
                switch (tecla.base) {
                    case ',': editor.esquerda(); break;
                    case '/': editor.direita(); break;
                    case ';': editor.vertical(false); break;
                    case '.': editor.vertical(true); break;
                    default: continue;
                }
            } else if (tecla.base == Entrada::Tab) limiteEditor = !editor.digitar('\t');
            else if (tecla.caractere >= 32 && tecla.caractere <= 126)
                limiteEditor = !editor.digitar(char(tecla.caractere));
            else continue;
            avisoSalvarTexto = nullptr;
            mudou = true;
        }
        return mudou;
    }

    void SessaoExplorador::desenharEditor() const {
        cabecalho("");
        auto& lcd = M5Cardputer.Display;
        lcd.setTextColor(Tema::titulo);
        nomeLimitado(Cartao::dados().atual().nome, Layout::margem, 2, Layout::util - 83);
        if (confirmarSaidaEditor) {
            linhaLista(0, saidaEditor == SaidaEditor::Continuar, Icones::Editar, "Continuar editando");
            linhaLista(1, saidaEditor == SaidaEditor::Salvar, Icones::Salvar, "Salvar");
            linhaLista(2, saidaEditor == SaidaEditor::Descartar, Icones::Excluir, "Descartar");
            dica("Setas: escolher   Enter: confirmar   Esc: voltar");
            return;
        }
        if (avisoEditor) {
            centralizar(avisoEditor, 56, Tema::texto);
            dica("Esc: voltar");
            return;
        }

        const size_t linha = editor.linha(), coluna = editor.coluna();
        char posicao[28];
        snprintf(posicao, sizeof posicao, "%s%u:%u", editor.modificado() ? "* " : "",
                 unsigned(linha + 1), unsigned(coluna + 1));
        escrever(posicao, Layout::largura - 45, 4, 74, Tema::secundario);
        fonte(Layout::Fonte::normal, true);
        lcd.setTextColor(Tema::texto);

        constexpr size_t linhas = 7, colunas = 16;
        constexpr int topo = Layout::Previa::topo, alturaLinha = 14;
        const size_t primeiraLinha = linha >= linhas ? linha - linhas + 1 : 0;
        const size_t primeiraColuna = coluna >= colunas ? coluna - colunas + 1 : 0;
        size_t inicio = editor.inicio();
        for (size_t n = 0; n < primeiraLinha; ++n) inicio = editor.proximo(editor.fimLinha(inicio));
        for (size_t n = 0; n < linhas; ++n) {
            const size_t fim = editor.fimLinha(inicio);
            size_t i = inicio;
            for (size_t c = 0; c < primeiraColuna && i < fim; ++c) i = editor.proximo(i);
            std::string trecho;
            int xCursor = -1;
            for (; i < fim; i = editor.proximo(i)) {
                if (i == editor.cursor()) xCursor = lcd.textWidth(trecho.c_str());
                const size_t antes = trecho.size();
                if (editor.texto()[i] == '\t') trecho += "  ";
                else trecho.append(editor.texto(), i, editor.proximo(i) - i);
                if (lcd.textWidth(trecho.c_str()) > Layout::util - 2) {
                    trecho.resize(antes);
                    break;
                }
            }
            if (i == fim && i == editor.cursor()) xCursor = lcd.textWidth(trecho.c_str());
            const int y = topo + int(n) * alturaLinha;
            lcd.setClipRect(Layout::margem, y, Layout::util, alturaLinha);
            lcd.drawString(trecho.c_str(), Layout::margem, y);
            if (xCursor >= 0) lcd.fillRect(Layout::margem + xCursor, y, 2, alturaLinha, Tema::destaque);
            lcd.clearClipRect();
            if (fim == editor.texto().size()) break;
            inicio = editor.proximo(fim);
        }
        dica(avisoSalvarTexto ? avisoSalvarTexto : limiteEditor ? "Limite de 8 KiB" :
             "Fn+setas: cursor   Enter: linha   Fn+Esc: sair");
    }
}
