#include "ui/Desempenho.h"
#include "VistaExplorador.h"
#include "Visualizador.h"
#include "config/Preferencias.h"
#include "ui/componentes/Lista.h"
#include "ui/componentes/Confirmacao.h"
#include "ui/telas/abertura/Cachorro.h"
#include "services/audio/Reprodutor.h"
#include <core/interface/Rolagem.h>
#include <algorithm>
#include <cstdio>

namespace Explorador {
    using namespace Menu;
    using Cartao::Operacao;
    static Rolagem::Rotulo movimentoDica;

    void Vista::atualizarDica() const {
        if (tela == Tela::ConfirmarExclusao ||
            (tela == Tela::Acoes && acoes.atual() == Cartao::Acoes::Colar && transferencia.pendente()))
            textoDeslizante(false);
    }

    void Vista::textoDeslizante(bool preparar) const {
        auto& lcd = M5Cardputer.Display;
        const bool excluir = tela == Tela::ConfirmarExclusao;
        const char* mensagem = excluir ? sd.atual().nome : transferencia.nome;
        const int largura = lcd.width() - 2 * Layout::espaco;
        if (preparar) {
            inicioRodape();
            movimentoDica.preparar(excluir ? inicioExclusao : millis(), lcd.textWidth(mensagem) - largura);
        }
        if (movimentoDica.parado() || !movimentoDica.mudou(millis(), Config::atual().passoMs)) return;
        const int rodape = inicioRodape();
        UI_PARCIAL();
        const int y = excluir ? 52 : rodape;
        const int altura = lcd.height() - rodape;
        lcd.setClipRect(Layout::espaco, y, largura, altura);
        lcd.fillRect(Layout::espaco, y, largura, altura, Tema::fundo);
        lcd.setTextColor(excluir ? Tema::texto : Tema::dica);
        lcd.drawString(mensagem, Layout::espaco - movimentoDica.deslocamentoX(), y);
        lcd.clearClipRect();
    }

    const char* Vista::trechoNome(unsigned pagina) const {
        const char* nome = sd.atual().nome;
        return nome + Cartao::trecho(nome, pagina * 30);
    }

    static void barra(unsigned preenchido, const char* rotulo) {
        auto& lcd = M5Cardputer.Display;
        lcd.drawRoundRect(17, 94, 206, 23, 3, Tema::secundario);
        if (preenchido) lcd.fillRect(20, 97, preenchido, 17, Tema::destaque);
        // Mantém o contraste do texto nas duas partes da barra.
        if (preenchido) {
            lcd.setClipRect(20, 97, preenchido, 17);
            escrever(rotulo, 120, 98, 86, Tema::fundo, Layout::Fonte::titulo);
        }
        if (preenchido < 200) {
            lcd.setClipRect(20 + preenchido, 97, 200 - preenchido, 17);
            escrever(rotulo, 120, 98, 86, Tema::dica, Layout::Fonte::titulo);
        }
        lcd.clearClipRect();
    }

    namespace IndicadorSD {
        static bool animando;
        static int ultimoProgresso = -2;
        static uint32_t fimTransferencia;

        static void progresso(uint32_t tempo, bool mover, int atual) {
            using T = Cartao::Transferencia;
            if (animando) Cachorro::atualizar(tempo, 58, 1.45f);
            if (atual == ultimoProgresso) return;
            UI_PARCIAL();
            ultimoProgresso = atual;
            if (atual == T::concluida) fimTransferencia = millis();
            const int percentual = atual == T::concluida ? 100 : atual >= T::finalizando ? 99 : atual;
            auto& lcd = M5Cardputer.Display;
            lcd.fillRect(8, 94, 224, 24, Tema::fundo);
            if (atual == T::cancelando) {
                escrever("Cancelando...", 120, 99, 220, Tema::texto);
            } else {
                char valor[12];
                snprintf(valor, sizeof valor, "%d%%", percentual);
                barra(percentual * 2, valor);
            }
            limparRodape();
            dica(atual < 0 || atual >= T::finalizando ? "Aguarde... Não remova o cartão" :
                 mover ? "Esc: cancelar antes de mover" : "Esc: cancelar");
        }

        void desenhar(Modo modo, Operacao op, bool mover, int atual, uint32_t tempo) {
            const bool colando = op == Operacao::Transferir;
            cabecalho(modo == Modo::Formatacao ? "Formatar cartão SD" : colando ? (mover ? "Mover" : "Copiar") : "Cartão SD");
            if (!animando) animando = Cachorro::iniciar(false);
            if (colando) {
                ultimoProgresso = -2;
                if (!animando) Menu::centralizar("Transferindo...", 52, Tema::texto);
                progresso(tempo, mover, atual);
                return;
            }
            if (animando) animar(tempo);
            else Menu::centralizar("Animação indisponível", 62, Tema::perigo, Layout::Fonte::titulo);
            dica(op == Operacao::Excluir ? "Excluindo... Não remova o cartão" :
                 (op == Operacao::SalvarNome || op == Operacao::SalvarTexto) ? "Salvando... Não remova o cartão" :
                 op == Operacao::Formatar ? "Formatando... Não remova o cartão" :
                 "Lendo cartão...   Esc: cancelar");
            return;
        }

        bool aguardarTransferencia(uint32_t tempo, bool mover, int atual) {
            progresso(tempo, mover, atual);
            return atual == Cartao::Transferencia::concluida &&
                   (tempo < 550 || millis() - fimTransferencia < 220);
        }

        void animar(uint32_t tempo) {
            if (animando) Cachorro::atualizar(tempo, 72);
        }

        void finalizar() {
            if (animando) Cachorro::finalizar();
            animando = false;
        }
    }

    static void tamanhoLegivel(uint64_t valor, char (&texto)[48]) {
        constexpr const char* unidades[] = {"B", "kB", "MB", "GB", "TB"};
        constexpr unsigned base = 1000;
        unsigned unidade = 0;
        double quantidade = valor;
        while (quantidade >= base && unidade < 4) {
            quantidade /= base;
            ++unidade;
        }
        snprintf(texto, sizeof texto, "%.*f %s", unidade ? 2 : 0, quantidade, unidades[unidade]);
    }

    static void espaco(const char* nome, uint64_t valor, int y) {
        char texto[48];
        tamanhoLegivel(valor, texto);
        auto& lcd = M5Cardputer.Display;
        fonte(Layout::Fonte::valor);
        const int larguraNome = lcd.textWidth(nome);
        const int x = (lcd.width() - larguraNome - lcd.textWidth(texto) - 20) / 2;
        lcd.setTextColor(Tema::secundario);
        lcd.drawString(nome, x, y);
        lcd.setTextColor(Tema::texto);
        lcd.drawString(texto, x + larguraNome + 20, y);
    }

    static void resumo(Espaco dados) {
        espaco("Total", dados.total, 23);
        espaco("Usado", dados.usado, 46);
        espaco("Livre", dados.livre(), 69);
        char rotulo[20];
        snprintf(rotulo, sizeof rotulo, "%u%% usado", dados.percentual());
        barra(dados.barra(), rotulo);
    }

    void Vista::atualizarConfirmacao() const {
        UI_PARCIAL();
        const auto acao = tela == Tela::ConfirmarExclusao ? "Excluir" : "Formatar";
        limparFaixa(Layout::Confirmacao::topo, Layout::Confirmacao::altura);
        botoesConfirmacao(acao, selecionado, true);
    }

    bool Vista::atualizarSelecao(unsigned antes) const {
        const unsigned atual = tela == Tela::Lista ? sd.pasta.indice() : acoes.linha;
        const auto mudanca = Linhas::mudanca(antes, atual);
        if (mudanca.completa()) return true;
        atualizarLinhas(mudanca, [&](Linhas linhas) {
            if (tela == Tela::Lista) lista(linhas);
            else menuAcoes(linhas);
        });
        return false;
    }

    void Vista::lista(Linhas linhas) const {
        auto& lcd = M5Cardputer.Display;
        if (linhas.completa()) {
            if (modo == Modo::Scripts) cabecalho("Simulação local");
            else if (sd.pasta.nivel) {
                cabecalho("SD /");
                nomeLimitado(strrchr(sd.pasta.caminho, '/') + 1, 44, 2, 188);
            } else cabecalho(modo == Modo::Audio ? "Reprodutor de áudio" : "Cartão SD");
        }
        for (unsigned i = 0; i < sd.quantidade; ++i) {
            if (!linhas.inclui(i)) continue;
            const bool voltar = sd.pasta.inicio() + i == 0;
            const auto& item = sd.entradas[i];
            const auto simbolo = voltar ? Icones::Voltar : item.diretorio ? Icones::Pasta : modo == Modo::Audio ? Icones::Audio : Icones::Documento;
            linhaLista(i, sd.pasta.indice() == i, simbolo, voltar ? "Voltar" : item.nome);
        }
        if (linhas.completa()) {
            // O total de entradas é desconhecido até a última página.
            if (sd.pasta.inicio()) lcd.fillTriangle(229, 30, 235, 30, 232, 25, Tema::destaque);
            if (sd.mais) lcd.fillTriangle(229, 110, 235, 110, 232, 115, Tema::destaque);
            if (!sd.pasta.inicio() && sd.quantidade == 1) Menu::centralizar(modo == Modo::Audio ? (sd.pasta.nivel ? "Nenhum áudio nesta pasta" : "Sem faixas em /audio") : modo == Modo::Scripts ? "Sem scripts em /scripts" : "Pasta vazia", 70, Tema::texto);
        }
        if (transferencia.pendente()) {
            dica(transferencia.mover ? "Mover: A > Colar   X: cancelar" : "Copiar: A > Colar   X: cancelar");
            return;
        }
        if (modo == Modo::Audio) {
            dica(!sd.pasta.linha ? "Enter / Esc: voltar" : sd.atual().diretorio ?
                 "Enter: abrir   Esc: voltar" : "Enter: reproduzir   Esc: voltar");
            return;
        }
        if (modo == Modo::Scripts) {
            dica(sd.pasta.linha ? "Enter: prévia   Esc: voltar" : "Enter / Esc: voltar");
            return;
        }
        dica(!sd.pasta.linha ? "A: ações   Enter / Esc: voltar" :
             sd.atual().diretorio ? "A: ações  Enter: abrir  Esc: voltar" : "A: ações  Enter: detalhes  Esc: voltar");
    }

    void Vista::menuAcoes(Linhas linhas) const {
        using A = Cartao::Acoes;
        struct Opcao { const char* nome; Icones::Simbolo icone; };
        constexpr Opcao opcoes[] = {
            {"Voltar", Icones::Voltar}, {"Nova pasta", Icones::Pasta}, {"Novo arquivo de texto", Icones::Editar},
            {"Renomear", Icones::Editar}, {"Copiar", Icones::Copiar}, {"Mover", Icones::Mover},
            {"Colar", Icones::Colar}, {"Excluir", Icones::Excluir}
        };
        static_assert(sizeof opcoes / sizeof *opcoes == A::Total, "Ações do cartão");
        if (linhas.completa()) cabecalho("Ações");
        const bool pasta = sd.atual().diretorio;
        const bool pendente = transferencia.pendente();
        const unsigned inicio = inicioLista(acoes.linha);
        const unsigned total = acoes.quantidade();
        for (unsigned i = inicio; i < total && i < inicio + linhasVisiveis; ++i) {
            if (!linhas.inclui(i - inicio)) continue;
            const auto item = acoes.item(i);
            const auto& opcao = opcoes[item];
            linhaLista(i - inicio, i == acoes.linha, opcao.icone, opcao.nome,
                       A::disponivel(item, pasta, pendente) ? nullptr : item == A::Colar ? "Vazio" : "Só arquivo");
        }
        if (linhas.completa()) rolagemLista(inicio, total);
        if (!acoes.linha) dica("Enter / Esc: voltar");
        else if (acoes.atual() == A::Colar && pendente) {
            textoDeslizante(true);
        } else if (acoes.atual() == A::Colar) dica("Escolha Copiar ou Mover antes");
        else if (!A::disponivel(acoes.atual(), pasta, pendente)) dica("Disponível apenas para arquivos");
        else dica("Enter: selecionar   Esc: voltar");
    }

    void Vista::detalhes() const {
        auto& lcd = M5Cardputer.Display;
        const char* nome = trechoNome(paginaNome);
        char texto[128];
        snprintf(texto, sizeof texto, "%.*s", int(Cartao::trecho(nome, 30)), nome);
        Menu::centralizar(texto, 24, Tema::destaque, Layout::Fonte::titulo);
        lcd.setTextSize(1);
        const auto linha = [&](int y, const char* chave, const char* valor) {
            lcd.setTextColor(Tema::secundario);
            lcd.drawString(chave, 8, y);
            lcd.setTextColor(Tema::texto);
            nomeLimitado(valor, 232 - std::min(154, int(lcd.textWidth(valor))), y, 154);
        };
        const char* ext = strrchr(sd.atual().nome, '.');
        const bool temExt = ext && ext != sd.atual().nome && ext[1];
        snprintf(texto, sizeof texto, "%s%s", temExt ? ext + 1 : "Sem extensão",
                 Visualizador::suportado() ? "" : " (sem prévia)");
        linha(44, "Formato", texto);
        char tamanho[48];
        tamanhoLegivel(arquivo.bytes, tamanho);
        if (arquivo.bytes >= 1000)
            snprintf(texto, sizeof texto, "%s (%llu B)", tamanho, (unsigned long long)arquivo.bytes);
        else snprintf(texto, sizeof texto, "%s", tamanho);
        linha(63, "Tamanho", texto);
        tm data = {};
        const bool valida = localtime_r(&arquivo.alterado, &data) && data.tm_year >= 80 &&
                            data.tm_year <= 207 && strftime(texto, sizeof texto, "%d/%m/%Y %H:%M", &data);
        linha(82, "Alterado", valida ? texto : "Indisponível");
        linha(101, "Pasta", sd.pasta.nivel ? sd.pasta.caminho + 3 : "/");
        if (Cartao::textoEditavel(sd.atual().nome))
            dica(*trechoNome(1) ? "< > nome   E: editar   Enter: prévia" :
                                 "E: editar   Enter: prévia   Esc: voltar");
        else if (Visualizador::suportado())
            dica(*trechoNome(1) ? "< > nome  Enter: abrir  Esc: voltar" : "Enter: abrir   Esc: voltar");
        else dica(*trechoNome(1) ? "< > nome   Esc: voltar" : "Enter / Esc: voltar");
    }

    void Vista::tempoAudio() const {
        const unsigned pos = Reprodutor::segundos(), fim = Reprodutor::duracao();
        char tempo[40];
        if (!fim) snprintf(tempo, sizeof tempo, "%02u:%02u", pos / 60, pos % 60);
        else snprintf(tempo, sizeof tempo, "%02u:%02u / %02u:%02u", pos / 60, pos % 60, fim / 60, fim % 60);
        Menu::centralizar(tempo, 68, Tema::texto, Layout::Fonte::titulo);
        auto& lcd = M5Cardputer.Display;
        lcd.fillRoundRect(Layout::inicioBarra, 98, Layout::barra, 5, 2, Tema::secundario);
        const unsigned percentual = Reprodutor::progresso();
        if (percentual) lcd.fillRect(Layout::inicioBarra, 98, Layout::barra * percentual / 100, 5, Tema::destaque);
    }

    void Vista::atualizarAudio() const {
        UI_PARCIAL();
        auto& lcd = M5Cardputer.Display;
        lcd.startWrite();
        limparFaixa(68, 17);
        lcd.fillRect(Layout::inicioBarra, 98, Layout::barra, 5, Tema::fundo);
        tempoAudio();
        lcd.endWrite();
    }

    void Vista::nome() const {
        campo.desenhar(51);
        Menu::centralizar(avisoNome ? avisoNome : "Fn + setas: mover cursor", 91, avisoNome ? Tema::perigo : Tema::secundario);
    }

    void Vista::atualizarNome() const {
        UI_PARCIAL();
        auto& lcd = M5Cardputer.Display;
        lcd.startWrite();
        limparFaixa(51, Layout::Campo::altura);
        limparFaixa(91, 14);
        nome();
        lcd.endWrite();
    }

    void Vista::desenhar() const {
        if (tela == Tela::Interno) {
            cabecalho("Interno");
            if (interno.arquivos.valido()) resumo(interno.arquivos);
            else if (interno.particao) {
                espaco("Partição", interno.particao, 34);
                Menu::centralizar("SPIFFS indisponível", 62, Tema::perigo, Layout::Fonte::titulo);
                Menu::centralizar("Uso e espaço livre desconhecidos", 87, Tema::secundario);
            } else Menu::centralizar("Partição não encontrada", 62, Tema::perigo, Layout::Fonte::titulo);
            dica("Enter: atualizar   Esc: voltar");
            return;
        }
        if (tela == Tela::Audio) {
            cabecalho("");
            nomeLimitado(sd.atual().nome, Layout::margem, 2, Layout::util);
            if (const char* erro = Reprodutor::erro()) {
                Menu::centralizar(erro, 50, Tema::perigo);
                Menu::centralizar("MP3 ou WAV PCM 8/16 bits", 77, Tema::secundario);
                dica("Enter: tentar de novo   Esc: voltar");
                return;
            }
            Menu::centralizar(Reprodutor::estado(), 36, Tema::titulo, Layout::Fonte::destaque);
            tempoAudio();
            dica(Reprodutor::tocando() ? "Enter: pausar   Esc: parar" :
                 "Enter: reproduzir   Esc: voltar");
            return;
        }
        if (tela == Tela::Previa) return Visualizador::desenhar(previaBadUsb);
        if (tela == Tela::Lista) return lista();
        if (tela == Tela::Acoes) return menuAcoes();
        if (tela == Tela::ConfirmarExclusao) {
            cabecalho("Excluir");
            confirmar(sd.atual().diretorio ? "Excluir pasta?" : "Excluir arquivo?", "",
                      "Excluir", selecionado, true);
            textoDeslizante(true);
            return;
        }
        if (tela == Tela::AvisoTransferencia) {
            using T = Cartao::Transferencia;
            cabecalho(transferencia.mover ? "Mover" : "Copiar");
            const char* texto = "Falha na transferência";
            switch (transferencia.resultado) {
                case T::Cancelada: texto = "Operação cancelada"; break;
                case T::SemEspaco: texto = "Sem espaço no cartão"; break;
                case T::SemOrigem: texto = "Origem indisponível"; break;
                case T::Parcial: texto = "Cópia incompleta no destino"; break;
                default: break;
            }
            Menu::centralizar(texto, 56, transferencia.resultado == T::Cancelada ? Tema::texto : Tema::perigo, Layout::Fonte::destaque);
            dica("Enter / Esc: voltar");
            return;
        }
        if (tela == Tela::ErroExclusao) {
            cabecalho("Excluir");
            Menu::centralizar(avisoExclusao, 55, Tema::perigo, Layout::Fonte::destaque);
            dica("Enter / Esc: voltar");
            return;
        }
        if (tela == Tela::Nome) {
            const bool nova = acoes.atual() == Cartao::Acoes::NovaPasta;
            cabecalho(nova ? "Nova pasta" : acoes.atual() == Cartao::Acoes::NovoTexto ? "Novo arquivo de texto" :
                      acoes.atual() == Cartao::Acoes::Colar ? "Colar" : "Renomear");
            Menu::centralizar(nova ? "Nome da pasta" : "Novo nome", 31, Tema::secundario);
            nome();
            dica("Enter: salvar   Esc: cancelar");
            return;
        }
        cabecalho(modo == Modo::Formatacao ? "Armazenamento" : tela == Tela::Arquivo ? "Arquivo" : "Cartão SD");
        if (tela == Tela::ConfirmarFormato) {
            confirmar("Formatar cartão SD?", "Todos os dados serão apagados!",
                      "Formatar", selecionado, true);
        } else if (tela == Tela::Formatado) {
            Menu::centralizar("Cartão formatado", 58, Tema::ativo, Layout::Fonte::destaque);
            dica("Enter / Esc: voltar");
        } else if (tela == Tela::Erro || tela == Tela::ErroFormato) {
            Menu::centralizar(tela == Tela::ErroFormato ? "Falha ao formatar" : modo == Modo::Audio ? "Áudio indisponível" : modo == Modo::Scripts ? "Scripts indisponíveis" : "Cartão indisponível", 40, Tema::perigo, Layout::Fonte::destaque);
            Menu::centralizar(modo == Modo::Audio ? "Verifique o SD e a pasta /audio" : modo == Modo::Scripts ? "Verifique o SD e a pasta /scripts" : "Verifique o cartão SD e a leitura", 75, Tema::secundario);
            dica(tela == Tela::ErroFormato ? "Enter / Esc: voltar" : "Enter: tentar de novo   Esc: voltar");
        } else if (tela == Tela::Resumo) {
            resumo({sd.total, sd.usado});
            dica("Enter: explorar   Esc: voltar");
        } else {
            detalhes();
        }
    }
}
