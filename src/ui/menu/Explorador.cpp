#include "Explorador.h"
#include "ui/componentes/CampoTexto.h"
#include <core/AcoesSD.h>
#include "Visualizador.h"
#include "config/Preferencias.h"
#include "ui/componentes/Lista.h"
#include "ui/componentes/Confirmacao.h"
#include "services/Cartao.h"
#include "services/Reprodutor.h"
#include "services/Interno.h"
#include <cstdio>
#include <atomic>
#include <algorithm>
#include <core/ControleSD.h>
#include <core/Rolagem.h>
#include "ui/abertura/Cachorro.h"

namespace Explorador {
    using namespace Menu;
    enum class Tela { Fechada, Lendo, Erro, ConfirmarFormato, Formatado, ErroFormato, Resumo, Lista, Acoes, Nome, AvisoTransferencia, ConfirmarExclusao, ErroExclusao, Arquivo, Previa, Audio, Interno };
    static Cartao::Acoes acoes;
    static Cartao::Transferencia transferencia;
    static int ultimoProgresso = -2;
    static uint32_t fimTransferencia;
    static CampoTexto<255> campo;
    static const char* avisoExclusao = nullptr;
    static const char* avisoNome = nullptr;
    static Interno::Consulta interno;
    static Tela tela = Tela::Fechada;
    static bool scripts;
    static bool audio;
    static bool formatacao = false;
    static bool afetaOrigem = false;
    static uint32_t consulta;
    static Cartao::Metadados arquivo;
    static unsigned paginaNome;
    static Cartao::Confirmacao confirmacao;
    static uint32_t inicioDica;
    static int ultimoX = -1;

    static bool exibeOrigem() {
        return tela == Tela::Acoes && acoes.atual() == Cartao::Acoes::Colar && transferencia.pendente();
    }

    static void textoDeslizante() {
        auto& lcd = M5Cardputer.Display;
        const bool excluir = tela == Tela::ConfirmarExclusao;
        const char* mensagem = excluir ? Cartao::dados().atual().nome : transferencia.nome;
        const int rodape = inicioRodape();
        const int y = excluir ? 52 : rodape;
        const int altura = lcd.height() - rodape;
        const int largura = lcd.width() - 12;
        const int excesso = lcd.textWidth(mensagem) - largura;
        const int x = Rolagem::deslocamento(millis() - inicioDica, excesso, Config::atual().passoMs);
        if (x == ultimoX) return;
        ultimoX = x;
        lcd.setClipRect(6, y, largura, altura);
        lcd.fillRect(6, y, largura, altura, Tema::fundo);
        lcd.setTextColor(excluir ? Tema::texto : Tema::dica);
        lcd.drawString(mensagem, excesso < 0 ? 6 - excesso / 2 : 6 - x, y);
        lcd.clearClipRect();
    }

    bool aberto() { return tela != Tela::Fechada; }

    static void falha() {
        Reprodutor::parar();
        transferencia.limpar();
        Visualizador::liberar();
        Cartao::fechar();
        tela = Tela::Erro;
    }

    // Somente a tarefa de leitura acessa o SD até publicar o resultado.
    struct Leitura {
        bool (*executar)();
        Tela destino;
        uint32_t inicio;
        bool exibir;
        bool animando;
        bool cancelar;
        std::atomic<bool> pronta{false};
        bool sucesso;
    };
    static Leitura leitura;

    static void ler(void*) {
        leitura.sucesso = leitura.executar();
        leitura.pronta.store(true);
        vTaskDelete(nullptr);
    }

    static bool iniciarLeitura(bool (*operacao)(), Tela destino, bool imediato = false) {
        leitura.executar = operacao;
        leitura.destino = destino;
        leitura.inicio = millis();
        leitura.exibir = imediato;
        leitura.animando = false;
        leitura.cancelar = false;
        leitura.pronta.store(false);
        tela = Tela::Lendo;
        if (xTaskCreate(ler, "leituraSD", 10240, nullptr, 1, nullptr) != pdPASS) {
            falha();
            return true;
        }
        return imediato;
    }

    bool simulando() { return Visualizador::simulando(); }
    void pararSimulacao() { Visualizador::pararSimulacao(); }

    void abrirAudio() {
        audio = true;
        scripts = formatacao = false;
        transferencia.limpar();
        iniciarLeitura(Cartao::montarAudio, Tela::Lista, true);
    }

    void abrirScripts() {
        audio = false;
        scripts = true;
        formatacao = false;
        transferencia.limpar();
        iniciarLeitura(Cartao::montarScripts, Tela::Lista, true);
    }

    void abrirFormatacao() {
        audio = false;
        scripts = false;
        formatacao = true;
        confirmacao = {};
        transferencia.limpar();
        iniciarLeitura(Cartao::montar, Tela::ConfirmarFormato, true);
    }

    void abrir() {
        audio = false;
        scripts = false;
        formatacao = false;
        transferencia.limpar();
        iniciarLeitura(Cartao::montar, Tela::Resumo, true);
    }

    static bool colar() { return Cartao::colar(transferencia); }

    static bool iniciarColagem() {
        transferencia.iniciar();
        return iniciarLeitura(colar, Tela::Lista, true);
    }

    static void editarNome(const char* nome, bool arquivo) {
        campo.abrir(nome);
        const char* ponto = strrchr(nome, '.');
        if (arquivo && ponto && ponto != nome)
            while (campo.entrada.cursor() > size_t(ponto - nome)) campo.entrada.esquerda();
        avisoNome = nullptr;
        tela = Tela::Nome;
    }

    static void barra(unsigned preenchido, const char* rotulo) {
        auto& lcd = M5Cardputer.Display;
        lcd.drawRoundRect(17, 94, 206, 23, 3, Tema::secundario);
        if (preenchido) lcd.fillRect(20, 97, preenchido, 17, Tema::destaque);
        // Mantém o contraste do texto nas duas partes da barra.
        if (preenchido) {
            lcd.setClipRect(20, 97, preenchido, 17);
            escrever(rotulo, 120, 98, 86, Tema::fundo, 1.25f);
        }
        if (preenchido < 200) {
            lcd.setClipRect(20 + preenchido, 97, 200 - preenchido, 17);
            escrever(rotulo, 120, 98, 86, Tema::dica, 1.25f);
        }
        lcd.clearClipRect();
    }

    static void progresso(uint32_t tempo) {
        using T = Cartao::Transferencia;
        if (leitura.animando) Cachorro::atualizar(tempo, 58, 1.45f);
        const int atual = transferencia.progresso.load();
        if (atual == ultimoProgresso) return;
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
        lcd.fillRect(0, inicioRodape(), 240, 14, Tema::fundo);
        dica(atual < 0 || atual >= T::finalizando ? "Aguarde... Não remova o cartão" :
             transferencia.mover ? "Esc: cancelar antes de mover" : "Esc: cancelar");
    }

    static bool excluir() {
        const auto& sd = Cartao::dados();
        afetaOrigem = transferencia.afetada(sd.pasta.caminho, sd.atual().nome);
        return Cartao::excluir(avisoExclusao);
    }

    static bool gravarNome() {
        const auto& sd = Cartao::dados();
        afetaOrigem = acoes.atual() == Cartao::Acoes::Renomear &&
                      strcmp(campo.entrada.texto(), sd.atual().nome) &&
                      transferencia.afetada(sd.pasta.caminho, sd.atual().nome);
        return Cartao::gravarNome(campo.entrada.texto(), acoes.atual() == Cartao::Acoes::NovaPasta, avisoNome);
    }

    bool editando() { return tela == Tela::Nome; }

    bool editar() {
        using Campo = CampoTexto<255>;
        switch (campo.ler()) {
            case Campo::Nenhum: return false;
            case Campo::Cancelar: tela = Tela::Acoes; break;
            case Campo::Limite: avisoNome = "Nome muito longo"; break;
            case Campo::Alterado: avisoNome = nullptr; break;
            case Campo::Confirmar:
                avisoNome = nullptr;
                if (acoes.atual() == Cartao::Acoes::Colar) {
                    avisoNome = Cartao::erroNome(campo.entrada.texto(), Cartao::dados().pasta, false);
                    if (avisoNome) return true;
                    strcpy(transferencia.nome, campo.entrada.texto());
                    return iniciarColagem();
                }
                return iniciarLeitura(gravarNome, Tela::Lista);
        }
        return true;
    }

    static bool atualizarLeitura() {
        const uint32_t tempo = millis() - leitura.inicio;
        if (leitura.executar == colar) {
            progresso(tempo);
            if (ultimoProgresso == Cartao::Transferencia::concluida &&
                (tempo < 550 || millis() - fimTransferencia < 220)) return false;
        }
        if (leitura.pronta.load() && (leitura.cancelar || (leitura.executar != Cartao::montar && leitura.executar != Cartao::montarScripts && leitura.executar != Cartao::montarAudio) ||
                                      tempo >= uint32_t(Config::atual().leituraMs))) {
            if (leitura.animando) Cachorro::finalizar();
            if (leitura.cancelar) {
                Visualizador::liberar();
                Cartao::fechar();
                tela = Tela::Fechada;
            } else if (leitura.sucesso) {
                tela = leitura.destino;
                if (leitura.executar == colar) {
                    using T = Cartao::Transferencia;
                    if (transferencia.resultado == T::Conflito) {
                        editarNome(transferencia.nome, true);
                        avisoNome = "Nome em uso. Escolha outro.";
                    } else if (transferencia.resultado != T::Sucesso) tela = Tela::AvisoTransferencia;
                }
                if (afetaOrigem && ((leitura.executar == excluir && !avisoExclusao) ||
                                   (leitura.executar == gravarNome && !avisoNome)))
                    transferencia.limpar();
                if (leitura.executar == gravarNome && avisoNome) tela = Tela::Nome;
                if (leitura.executar == excluir && avisoExclusao) tela = Tela::ErroExclusao;
                consulta = millis();
            } else {
                falha();
                if (leitura.executar == Cartao::formatar) tela = Tela::ErroFormato;
            }
            return true;
        }
        if (!leitura.exibir && tempo >= 120) {
            leitura.exibir = true;
            return true;
        }
        if (leitura.animando && leitura.executar != colar) Cachorro::atualizar(tempo, 72);
        return false;
    }

    void abrirInterno() {
        audio = false;
        scripts = false;
        formatacao = false;
        interno = Interno::consultar();
        tela = Tela::Interno;
    }

    bool verificar() {
        if (tela == Tela::Lendo) return atualizarLeitura();
        if (tela == Tela::Audio && Reprodutor::atualizar()) return true;
        if (tela == Tela::Previa && Visualizador::atualizarSimulacao()) return true;
        if (tela == Tela::Interno || tela == Tela::ErroFormato) return false;
        if (exibeOrigem() || tela == Tela::ConfirmarExclusao) textoDeslizante();
        if (!aberto() || tela == Tela::Erro || millis() - consulta < 2000) return false;
        consulta = millis();
        if (Cartao::presente()) return false;
        falha();
        return true;
    }

    static const char* trechoNome(unsigned pagina) {
        const char* nome = Cartao::dados().atual().nome;
        return nome + Cartao::trecho(nome, pagina * 30);
    }

    bool tratar(Acao acao) {
        if (tela == Tela::Lendo) {
            if (leitura.executar == colar) {
                if (acao == Acao::Voltar) transferencia.cancelar();
                return false;
            }
            if (acao == Acao::Voltar && leitura.executar != Cartao::formatar &&
                leitura.executar != gravarNome && leitura.executar != excluir) leitura.cancelar = true;
            return false;
        }
        const auto& sd = Cartao::dados();
        const bool voltar = acao == Acao::Voltar;
        const bool enter = acao == Acao::Confirmar;
        if (tela == Tela::Lista && acao == Acao::LimparTransferencia && transferencia.pendente()) {
            transferencia.limpar();
            return true;
        }
        if (!scripts && !audio && tela == Tela::Lista && acao == Acao::Acoes) {
            acoes.abrir(sd.pasta.linha != 0);
            tela = Tela::Acoes;
            return true;
        }
        if (tela == Tela::AvisoTransferencia) {
            if (!voltar && !enter) return false;
            tela = Tela::Lista;
            return true;
        }
        if (tela == Tela::Acoes) {
            using A = Cartao::Acoes;
            if (voltar || (enter && acoes.atual() == A::Voltar)) tela = Tela::Lista;
            else if (acao == Acao::Cima || acao == Acao::Baixo) acoes.mover(acao == Acao::Baixo);
            else if (!enter || !A::disponivel(acoes.atual(), sd.atual().diretorio, transferencia.pendente()))
                return false;
            else if (acoes.atual() == A::Copiar || acoes.atual() == A::Mover) {
                if (!transferencia.selecionar(sd.pasta.caminho, sd.atual().nome, acoes.atual() == A::Mover))
                    return false;
                tela = Tela::Lista;
            } else if (acoes.atual() == A::Colar) {
                avisoNome = Cartao::erroNome(transferencia.nome, sd.pasta, false);
                if (!avisoNome) return iniciarColagem();
                editarNome(transferencia.nome, true);
                avisoNome = "Escolha outro nome";
            } else if (acoes.atual() == A::Excluir) {
                confirmacao = {};
                inicioDica = millis();
                tela = Tela::ConfirmarExclusao;
            } else {
                const bool renomear = acoes.atual() == A::Renomear;
                editarNome(renomear ? sd.atual().nome : "", renomear && !sd.atual().diretorio);
            }
            return true;
        }
        if (tela == Tela::Interno) {
            if (voltar) tela = Tela::Fechada;
            else if (enter) abrirInterno();
            else return false;
            return true;
        }
        if (tela == Tela::ErroExclusao) {
            if (!enter && !voltar) return false;
            tela = Tela::Lista;
            return true;
        }
        if (tela == Tela::ConfirmarExclusao || tela == Tela::ConfirmarFormato) {
            const bool exclusao = tela == Tela::ConfirmarExclusao;
            using Resultado = Cartao::Confirmacao::Resultado;
            const auto resultado = confirmacao.aplicar(acao);
            if (resultado == Resultado::Confirmar) {
                if (exclusao) return iniciarLeitura(excluir, Tela::Lista);
                transferencia.limpar();
                return iniciarLeitura(Cartao::formatar, Tela::Formatado, true);
            }
            if (resultado == Resultado::Cancelar) {
                if (exclusao) tela = Tela::Acoes;
                else {
                    Cartao::fechar();
                    tela = Tela::Fechada;
                }
            }
            return true;
        }
        if (tela == Tela::Formatado || tela == Tela::ErroFormato) {
            if (!enter && !voltar) return false;
            Cartao::fechar();
            tela = Tela::Fechada;
            return true;
        }
        if (tela == Tela::Erro || tela == Tela::Resumo) {
            if (voltar) {
                Cartao::fechar();
                tela = Tela::Fechada;
            } else if (!enter) return false;
            else if (formatacao) abrirFormatacao();
            else if (audio) abrirAudio();
            else if (scripts) abrirScripts();
            else if (tela == Tela::Erro) abrir();
            else return iniciarLeitura([] { return Cartao::presente() && Cartao::listar(); }, Tela::Lista);
        } else if (tela == Tela::Audio) {
            if (voltar) {
                Reprodutor::parar();
                tela = Tela::Lista;
            } else if (enter) Reprodutor::alternar();
            else return false;
        } else if (tela == Tela::Previa) {
            if (simulando()) {
                if (!enter && !voltar) return false;
                pararSimulacao();
            } else if (scripts && enter) {
                Visualizador::iniciarSimulacao();
            } else if (voltar || enter) {
                Visualizador::liberar();
                tela = scripts ? Tela::Lista : Tela::Arquivo;
            } else {
                const bool avancar = acao == Acao::Direita || acao == Acao::Baixo;
                if (!avancar && acao != Acao::Esquerda && acao != Acao::Cima) return false;
                if (!Visualizador::mover(avancar)) return false;
                return iniciarLeitura(Visualizador::carregar, Tela::Previa);
            }
        } else if (tela == Tela::Arquivo) {
            if (enter && Visualizador::suportado()) {
                Visualizador::iniciar(arquivo.bytes);
                return iniciarLeitura(Visualizador::carregar, Tela::Previa);
            }
            if (voltar || enter) tela = Tela::Lista;
            else if (acao == Acao::Direita && *trechoNome(paginaNome + 1)) ++paginaNome;
            else if (acao == Acao::Esquerda && paginaNome) --paginaNome;
            else return false;
        } else if (voltar || (enter && !sd.pasta.linha)) {
            if (scripts || (audio && !sd.pasta.nivel)) {
                Cartao::fechar();
                tela = Tela::Fechada;
            } else if (!sd.pasta.nivel) tela = Tela::Resumo;
            else return iniciarLeitura(Cartao::subir, Tela::Lista);
        } else if (acao == Acao::Cima || acao == Acao::Baixo) {
            const bool abaixo = acao == Acao::Baixo;
            if (abaixo && sd.mais && sd.pasta.indice() + 1 == Cartao::porPagina)
                return iniciarLeitura([] { return Cartao::mover(true); }, Tela::Lista);
            if (!abaixo && sd.pasta.linha && !sd.pasta.indice())
                return iniciarLeitura([] { return Cartao::mover(false); }, Tela::Lista);
            if (!Cartao::mover(abaixo)) falha();
        } else if (enter) {
            if (scripts) {
                return iniciarLeitura([] {
                    if (!Cartao::metadados(arquivo)) return false;
                    Visualizador::iniciar(arquivo.bytes, true);
                    return Visualizador::carregar();
                }, Tela::Previa);
            }
            if (sd.atual().diretorio)
                return iniciarLeitura([] { return Cartao::presente() && Cartao::entrar(); }, Tela::Lista);
            if (audio) {
                tela = Tela::Audio;
                Reprodutor::iniciar();
                return true;
            }
            paginaNome = 0;
            return iniciarLeitura([] { return Cartao::presente() && Cartao::metadados(arquivo); }, Tela::Arquivo);
        } else return false;
        return true;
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
        lcd.setFont(&fonts::efontJA_12_b);
        lcd.setTextSize(1.75f);
        const int x = (lcd.width() - lcd.textWidth(nome) - lcd.textWidth(texto) - 20) / 2;
        lcd.setTextColor(Tema::secundario);
        lcd.drawString(nome, x, y);
        lcd.setTextColor(Tema::texto);
        lcd.drawString(texto, x + lcd.textWidth(nome) + 20, y);
    }

    static void resumo(Espaco dados) {
        espaco("Total", dados.total, 23);
        espaco("Usado", dados.usado, 46);
        espaco("Livre", dados.livre(), 69);
        char rotulo[20];
        snprintf(rotulo, sizeof rotulo, "%u%% usado", dados.percentual());
        barra(dados.barra(), rotulo);
    }

    static void lista() {
        const auto& sd = Cartao::dados();
        auto& lcd = M5Cardputer.Display;
        if (scripts) cabecalho("Simulação local");
        else if (sd.pasta.nivel) {
            cabecalho("SD /");
            nomeLimitado(strrchr(sd.pasta.caminho, '/') + 1, 44, 2, 188);
        } else cabecalho(audio ? "Reprodutor de áudio" : "Cartão SD");

        for (unsigned i = 0; i < sd.quantidade; ++i) {
            const bool voltar = sd.pasta.inicio() + i == 0;
            const auto& item = sd.entradas[i];
            const auto simbolo = voltar ? Icones::Voltar : item.diretorio ? Icones::Pasta : audio ? Icones::Audio : Icones::Documento;
            linhaLista(i, sd.pasta.indice() == i, simbolo, voltar ? "Voltar" : item.nome);
        }
        // O total de entradas é desconhecido até a última página.
        if (sd.pasta.inicio()) lcd.fillTriangle(229, 30, 235, 30, 232, 25, Tema::destaque);
        if (sd.mais) lcd.fillTriangle(229, 110, 235, 110, 232, 115, Tema::destaque);
        if (!sd.pasta.inicio() && sd.quantidade == 1) escrever(audio ? (sd.pasta.nivel ? "Nenhum áudio nesta pasta" : "Sem faixas em /audio") : scripts ? "Sem scripts em /scripts" : "Pasta vazia", 120, 70, 224, Tema::texto);
        if (transferencia.pendente()) {
            dica(transferencia.mover ? "Mover: A > Colar   X: cancelar" : "Copiar: A > Colar   X: cancelar");
            return;
        }
        if (audio) {
            dica(!sd.pasta.linha ? "Enter / Esc: voltar" : sd.atual().diretorio ?
                 "Enter: abrir   Esc: voltar" : "Enter: reproduzir   Esc: voltar");
            return;
        }
        if (scripts) {
            dica(sd.pasta.linha ? "Enter: prévia   Esc: voltar" : "Enter / Esc: voltar");
            return;
        }
        dica(!sd.pasta.linha ? "A: ações   Enter / Esc: voltar" :
             sd.atual().diretorio ? "A: ações  Enter: abrir  Esc: voltar" : "A: ações  Enter: detalhes  Esc: voltar");
    }

    static void menuAcoes() {
        using A = Cartao::Acoes;
        struct Opcao { const char* nome; Icones::Simbolo icone; };
        constexpr Opcao opcoes[] = {
            {"Voltar", Icones::Voltar}, {"Nova pasta", Icones::Pasta}, {"Renomear", Icones::Editar},
            {"Copiar", Icones::Copiar}, {"Mover", Icones::Mover}, {"Colar", Icones::Colar},
            {"Excluir", Icones::Excluir}
        };
        static_assert(sizeof opcoes / sizeof *opcoes == A::Total, "Ações do cartão");
        cabecalho("Ações");
        const bool pasta = Cartao::dados().atual().diretorio;
        const bool pendente = transferencia.pendente();
        const unsigned inicio = inicioLista(acoes.linha);
        const unsigned total = acoes.quantidade();
        for (unsigned i = inicio; i < total && i < inicio + linhasVisiveis; ++i) {
            const auto item = acoes.item(i);
            const auto& opcao = opcoes[item];
            linhaLista(i - inicio, i == acoes.linha, opcao.icone, opcao.nome,
                       A::disponivel(item, pasta, pendente) ? nullptr : item == A::Colar ? "Vazio" : "Só arquivo");
        }
        rolagemLista(inicio, total);
        if (!acoes.linha) dica("Enter / Esc: voltar");
        else if (exibeOrigem()) {
            inicioDica = millis();
            ultimoX = -1;
            textoDeslizante();
        } else if (acoes.atual() == A::Colar) dica("Escolha Copiar ou Mover antes");
        else if (!A::disponivel(acoes.atual(), pasta, pendente)) dica("Disponível apenas para arquivos");
        else dica("Enter: selecionar   Esc: voltar");
    }

    static void detalhes() {
        auto& lcd = M5Cardputer.Display;
        const auto& sd = Cartao::dados();
        const char* nome = trechoNome(paginaNome);
        char texto[128];
        snprintf(texto, sizeof texto, "%.*s", int(Cartao::trecho(nome, 30)), nome);
        escrever(texto, 120, 24, 224, Tema::destaque, 1.25f);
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
        if (Visualizador::suportado())
            dica(*trechoNome(1) ? "< > nome  Enter: abrir  Esc: voltar" : "Enter: abrir   Esc: voltar");
        else dica(*trechoNome(1) ? "< > nome   Esc: voltar" : "Enter / Esc: voltar");
    }

    void desenhar() {
        if (tela == Tela::Lendo) {
            const bool colando = leitura.executar == colar;
            cabecalho(formatacao ? "Formatar cartão SD" : colando ? (transferencia.mover ? "Mover" : "Copiar") : "Cartão SD");
            if (!leitura.animando) leitura.animando = Cachorro::iniciar(false);
            if (colando) {
                ultimoProgresso = -2;
                if (!leitura.animando) escrever("Transferindo...", 120, 52, 224, Tema::texto);
                progresso(millis() - leitura.inicio);
                return;
            }
            if (leitura.animando) Cachorro::atualizar(0, 72);
            else escrever("Animação indisponível", 120, 62, 224, Tema::perigo, 1.25f);
            dica(leitura.executar == excluir ? "Excluindo... Não remova o cartão" :
                 leitura.executar == gravarNome ? "Salvando... Não remova o cartão" :
                 leitura.executar == Cartao::formatar ? "Formatando... Não remova o cartão" :
                 "Lendo cartão...   Esc: cancelar");
            return;
        }
        const auto& sd = Cartao::dados();
        if (tela == Tela::Interno) {
            cabecalho("Interno");
            if (interno.arquivos.valido()) resumo(interno.arquivos);
            else if (interno.particao) {
                espaco("Partição", interno.particao, 34);
                escrever("SPIFFS indisponível", 120, 62, 224, Tema::perigo, 1.25f);
                escrever("Uso e espaço livre desconhecidos", 120, 87, 224, Tema::secundario);
            } else escrever("Partição não encontrada", 120, 62, 224, Tema::perigo, 1.25f);
            dica("Enter: atualizar   Esc: voltar");
            return;
        }
        if (tela == Tela::Audio) {
            cabecalho("");
            nomeLimitado(sd.atual().nome, 8, 2, 224);
            if (const char* erro = Reprodutor::erro()) {
                escrever(erro, 120, 50, 224, Tema::perigo);
                escrever("MP3 ou WAV PCM 8/16 bits", 120, 77, 224, Tema::secundario);
                dica("Enter: tentar de novo   Esc: voltar");
                return;
            }
            const unsigned pos = Reprodutor::segundos(), fim = Reprodutor::duracao();
            char tempo[40];
            if (!fim) snprintf(tempo, sizeof tempo, "%02u:%02u", pos / 60, pos % 60);
            else snprintf(tempo, sizeof tempo, "%02u:%02u / %02u:%02u", pos / 60, pos % 60, fim / 60, fim % 60);
            escrever(Reprodutor::estado(), 120, 36, 224, Tema::titulo, 1.5f);
            escrever(tempo, 120, 68, 224, Tema::texto, 1.25f);
            auto& lcd = M5Cardputer.Display;
            lcd.fillRoundRect(20, 98, 200, 5, 2, Tema::secundario);
            const unsigned percentual = Reprodutor::progresso();
            if (percentual) lcd.fillRect(20, 98, 2 * percentual, 5, Tema::destaque);
            dica(Reprodutor::tocando() ? "Enter: pausar   Esc: parar" :
                 "Enter: reproduzir   Esc: voltar");
            return;
        }
        if (tela == Tela::Previa) return Visualizador::desenhar();
        if (tela == Tela::Lista) return lista();
        if (tela == Tela::Acoes) return menuAcoes();
        if (tela == Tela::ConfirmarExclusao) {
            cabecalho("Excluir");
            confirmar(sd.atual().diretorio ? "Excluir pasta?" : "Excluir arquivo?", "",
                      "Excluir", confirmacao.selecionado, true);
            ultimoX = -1;
            textoDeslizante();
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
            escrever(texto, 120, 56, 224, transferencia.resultado == T::Cancelada ? Tema::texto : Tema::perigo, 1.5f);
            dica("Enter / Esc: voltar");
            return;
        }
        if (tela == Tela::ErroExclusao) {
            cabecalho("Excluir");
            escrever(avisoExclusao, 120, 55, 224, Tema::perigo, 1.5f);
            dica("Enter / Esc: voltar");
            return;
        }
        if (tela == Tela::Nome) {
            const bool nova = acoes.atual() == Cartao::Acoes::NovaPasta;
            cabecalho(nova ? "Nova pasta" : acoes.atual() == Cartao::Acoes::Colar ? "Colar" : "Renomear");
            escrever(nova ? "Nome da pasta" : "Novo nome", 120, 31, 224, Tema::secundario);
            campo.desenhar(51);
            escrever(avisoNome ? avisoNome : "Fn + setas: mover cursor", 120, 91, 224,
                     avisoNome ? Tema::perigo : Tema::secundario);
            dica("Enter: salvar   Esc: cancelar");
            return;
        }
        cabecalho(formatacao ? "Armazenamento" : tela == Tela::Arquivo ? "Arquivo" : "Cartão SD");
        if (tela == Tela::ConfirmarFormato) {
            confirmar("Formatar cartão SD?", "Todos os dados serão apagados!",
                      "Formatar", confirmacao.selecionado, true);
        } else if (tela == Tela::Formatado) {
            escrever("Cartão formatado", 120, 58, 224, Tema::ativo, 1.5f);
            dica("Enter / Esc: voltar");
        } else if (tela == Tela::Erro || tela == Tela::ErroFormato) {
            escrever(tela == Tela::ErroFormato ? "Falha ao formatar" : audio ? "Áudio indisponível" : scripts ? "Scripts indisponíveis" : "Cartão indisponível", 120, 40, 224, Tema::perigo, 1.5f);
            escrever(audio ? "Verifique o SD e a pasta /audio" : scripts ? "Verifique o SD e a pasta /scripts" : "Verifique o cartão SD e a leitura", 120, 75, 224, Tema::secundario);
            dica(tela == Tela::ErroFormato ? "Enter / Esc: voltar" : "Enter: tentar de novo   Esc: voltar");
        } else if (tela == Tela::Resumo) {
            resumo({sd.total, sd.usado});
            dica("Enter: explorar   Esc: voltar");
        } else {
            detalhes();
        }
    }
}
