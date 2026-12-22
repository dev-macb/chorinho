#include "Explorador.h"
#include "Visualizador.h"
#include "config/Preferencias.h"
#include "ui/componentes/Lista.h"
#include "ui/componentes/Confirmacao.h"
#include "services/Cartao.h"
#include "services/Interno.h"
#include <cstdio>
#include <atomic>
#include <algorithm>
#include <core/ControleSD.h>
#include "ui/abertura/Cachorro.h"

namespace Explorador {
    using namespace Menu;
    enum class Tela { Fechada, Lendo, Erro, ConfirmarFormato, Formatado, ErroFormato, Resumo, Lista, Arquivo, Previa, Interno };
    static Interno::Consulta interno;
    static Tela tela = Tela::Fechada;
    static uint32_t consulta;
    static Cartao::Metadados arquivo;
    static unsigned paginaNome;
    static Cartao::Confirmacao confirmacao;
    static uint32_t inicioDica;
    static int ultimoX = -1;

    static void ajudaResumo() {
        constexpr char texto[] = "Enter: explorar    F: formatar cartão SD    Esc: voltar";
        auto& lcd = M5Cardputer.Display;
        const int y = inicioRodape();
        const int largura = lcd.width() - 12;
        const int x = Cartao::deslocamento(millis() - inicioDica, lcd.textWidth(texto) - largura, Config::atual().passoMs);
        if (x == ultimoX) return;
        ultimoX = x;
        lcd.setClipRect(6, y, largura, lcd.height() - y);
        lcd.fillRect(6, y, largura, lcd.height() - y, Tema::fundo);
        lcd.setTextColor(Tema::dica);
        lcd.drawString(texto, 6 - x, y);
        lcd.clearClipRect();
    }

    bool aberto() { return tela != Tela::Fechada; }

    static void falha() {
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

    void abrir() {
        iniciarLeitura(Cartao::montar, Tela::Resumo, true);
    }

    static bool atualizarLeitura() {
        const uint32_t tempo = millis() - leitura.inicio;
        if (leitura.pronta.load() && (leitura.cancelar || leitura.executar != Cartao::montar ||
                                      tempo >= uint32_t(Config::atual().leituraMs))) {
            if (leitura.animando) Cachorro::finalizar();
            if (leitura.cancelar) {
                Visualizador::liberar();
                Cartao::fechar();
                tela = Tela::Fechada;
            } else if (leitura.sucesso) {
                tela = leitura.destino;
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
        if (leitura.animando) Cachorro::atualizar(tempo, 72);
        return false;
    }

    void abrirInterno() {
        interno = Interno::consultar();
        tela = Tela::Interno;
    }

    bool verificar() {
        if (tela == Tela::Lendo) return atualizarLeitura();
        if (tela == Tela::Interno || tela == Tela::ErroFormato) return false;
        if (tela == Tela::Resumo) ajudaResumo();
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
            if (acao == Acao::Voltar && leitura.executar != Cartao::formatar) leitura.cancelar = true;
            return false;
        }
        const auto& sd = Cartao::dados();
        const bool voltar = acao == Acao::Voltar;
        const bool enter = acao == Acao::Confirmar;
        if (tela == Tela::Interno) {
            if (voltar) tela = Tela::Fechada;
            else if (enter) abrirInterno();
            else return false;
            return true;
        }
        if (tela == Tela::Resumo && acao == Acao::Formatar) {
            confirmacao = {};
            tela = Tela::ConfirmarFormato;
            return true;
        }
        if (tela == Tela::ConfirmarFormato) {
            using Resultado = Cartao::Confirmacao::Resultado;
            const auto resultado = confirmacao.aplicar(acao);
            if (resultado == Resultado::Formatar)
                return iniciarLeitura(Cartao::formatar, Tela::Formatado, true);
            if (resultado == Resultado::Cancelar) tela = Tela::Resumo;
            return true;
        }
        if (tela == Tela::Formatado) {
            if (!enter && !voltar) return false;
            tela = Tela::Resumo;
            return true;
        }
        if (tela == Tela::Erro || tela == Tela::ErroFormato || tela == Tela::Resumo) {
            if (voltar) {
                Cartao::fechar();
                tela = Tela::Fechada;
            } else if (!enter) return false;
            else if (tela != Tela::Resumo) abrir();
            else return iniciarLeitura([] { return Cartao::presente() && Cartao::listar(); }, Tela::Lista);
        } else if (tela == Tela::Previa) {
            if (voltar || enter) {
                Visualizador::liberar();
                tela = Tela::Arquivo;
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
            if (!sd.pasta.nivel) tela = Tela::Resumo;
            else return iniciarLeitura(Cartao::subir, Tela::Lista);
        } else if (acao == Acao::Cima || acao == Acao::Baixo) {
            const bool abaixo = acao == Acao::Baixo;
            if (abaixo && sd.mais && sd.pasta.indice() + 1 == Cartao::porPagina)
                return iniciarLeitura([] { return Cartao::mover(true); }, Tela::Lista);
            if (!abaixo && sd.pasta.linha && !sd.pasta.indice())
                return iniciarLeitura([] { return Cartao::mover(false); }, Tela::Lista);
            if (!Cartao::mover(abaixo)) falha();
        } else if (enter) {
            if (sd.atual().diretorio)
                return iniciarLeitura([] { return Cartao::presente() && Cartao::entrar(); }, Tela::Lista);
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
        auto& lcd = M5Cardputer.Display;
        lcd.drawRoundRect(17, 94, 206, 23, 3, Tema::secundario);
        const unsigned preenchido = dados.barra();
        if (preenchido) lcd.fillRect(20, 97, preenchido, 17, Tema::destaque);
        char rotulo[20];
        snprintf(rotulo, sizeof rotulo, "%u%% usado", dados.percentual());
        // A cor do texto acompanha a divisão entre a área usada e a livre.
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

    static void lista() {
        const auto& sd = Cartao::dados();
        auto& lcd = M5Cardputer.Display;
        if (sd.pasta.nivel) {
            cabecalho("SD /");
            nomeLimitado(strrchr(sd.pasta.caminho, '/') + 1, 44, 2, 188);
        } else cabecalho("Cartão SD");

        for (unsigned i = 0; i < sd.quantidade; ++i) {
            const bool voltar = sd.pasta.inicio() + i == 0;
            const auto& item = sd.entradas[i];
            const auto simbolo = voltar ? Icones::Voltar : item.diretorio ? Icones::Pasta : Icones::Documento;
            linhaLista(i, sd.pasta.indice() == i, simbolo, voltar ? "Voltar" : item.nome);
        }
        // O total de entradas é desconhecido até a última página.
        if (sd.pasta.inicio()) lcd.fillTriangle(229, 30, 235, 30, 232, 25, Tema::destaque);
        if (sd.mais) lcd.fillTriangle(229, 110, 235, 110, 232, 115, Tema::destaque);
        if (!sd.pasta.inicio() && sd.quantidade == 1) escrever("Pasta vazia", 120, 70, 224, Tema::texto);
        dica(!sd.pasta.linha ? "Enter / Esc: voltar" :
             sd.atual().diretorio ? "Enter: abrir   Esc: voltar" : "Enter: detalhes   Esc: voltar");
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
            cabecalho("Cartão SD");
            if (!leitura.animando) leitura.animando = Cachorro::iniciar(false);
            if (leitura.animando) Cachorro::atualizar(0, 72);
            else escrever("Animação indisponível", 120, 62, 224, Tema::perigo, 1.25f);
            dica(leitura.executar == Cartao::formatar ? "Formatando... Não remova o cartão" :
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
        if (tela == Tela::Previa) return Visualizador::desenhar();
        if (tela == Tela::Lista) return lista();
        cabecalho(tela == Tela::Arquivo ? "Arquivo" : "Cartão SD");
        if (tela == Tela::ConfirmarFormato) {
            confirmar("Formatar cartão SD?", "Todos os dados serão apagados!",
                      "Formatar", confirmacao.selecionado, true);
        } else if (tela == Tela::Formatado) {
            escrever("Cartão formatado", 120, 58, 224, Tema::ativo, 1.5f);
            dica("Enter / Esc: voltar");
        } else if (tela == Tela::Erro || tela == Tela::ErroFormato) {
            escrever(tela == Tela::ErroFormato ? "Falha ao formatar" : "Cartão indisponível", 120, 40, 224, Tema::perigo, 1.5f);
            escrever("Verifique o cartão SD e a leitura", 120, 75, 224, Tema::secundario);
            dica("Enter: tentar de novo   Esc: voltar");
        } else if (tela == Tela::Resumo) {
            resumo({sd.total, sd.usado});
            inicioDica = millis();
            ultimoX = -1;
            ajudaResumo();
        } else {
            detalhes();
        }
    }
}
