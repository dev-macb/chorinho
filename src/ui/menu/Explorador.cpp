#include "Explorador.h"
#include "Lista.h"
#include "services/Cartao.h"
#include "services/Interno.h"
#include <cstdio>
#include <atomic>
#include "ui/abertura/Cachorro.h"

namespace Explorador {
    using namespace Menu;
    enum class Tela { Fechada, Lendo, Erro, Resumo, Lista, Arquivo, Interno };
    static Interno::Consulta interno;
    static Tela tela = Tela::Fechada;
    static uint32_t consulta;
    static uint64_t bytes;
    static unsigned paginaNome;

    bool aberto() { return tela != Tela::Fechada; }

    static void falha() {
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
        if (xTaskCreate(ler, "leituraSD", 6144, nullptr, 1, nullptr) != pdPASS) {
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
        if (leitura.pronta.load()) {
            if (leitura.animando) Cachorro::finalizar();
            if (leitura.cancelar) {
                Cartao::fechar();
                tela = Tela::Fechada;
            } else if (leitura.sucesso) {
                tela = leitura.destino;
                consulta = millis();
            } else falha();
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
        if (tela == Tela::Interno) return false;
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
            if (acao == Acao::Voltar) leitura.cancelar = true;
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
        if (tela == Tela::Erro || tela == Tela::Resumo) {
            if (voltar) {
                Cartao::fechar();
                tela = Tela::Fechada;
            } else if (!enter) return false;
            else if (tela == Tela::Erro) abrir();
            else return iniciarLeitura([] { return Cartao::presente() && Cartao::listar(); }, Tela::Lista);
        } else if (tela == Tela::Arquivo) {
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
            return iniciarLeitura([] { return Cartao::presente() && Cartao::tamanho(bytes); }, Tela::Arquivo);
        } else return false;
        return true;
    }

    static void espaco(const char* nome, uint64_t valor, int y) {
        char texto[48];
        constexpr const char* unidades[] = {"B", "kB", "MB", "GB", "TB"};
        constexpr unsigned base = 1000;
        unsigned unidade = 0;
        double quantidade = valor;
        while (quantidade >= base && unidade < 4) {
            quantidade /= base;
            ++unidade;
        }
        snprintf(texto, sizeof texto, "%.*f %s", unidade ? 2 : 0, quantidade, unidades[unidade]);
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

    void desenhar() {
        if (tela == Tela::Lendo) {
            cabecalho("Cartão SD");
            leitura.animando = Cachorro::iniciar(false);
            if (leitura.animando) Cachorro::atualizar(0, 72);
            else escrever("Animação indisponível", 120, 62, 224, Tema::perigo, 1.25f);
            dica("Lendo cartão...   Esc: cancelar");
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
        if (tela == Tela::Lista) return lista();
        cabecalho(tela == Tela::Arquivo ? "Arquivo" : "Cartão SD");
        if (tela == Tela::Erro) {
            escrever("Cartão indisponível", 120, 40, 224, Tema::perigo, 1.5f);
            escrever("Verifique o cartão SD e a leitura", 120, 75, 224, Tema::secundario);
            dica("Enter: tentar de novo   Esc: voltar");
        } else if (tela == Tela::Resumo) {
            resumo({sd.total, sd.usado});
            dica("Enter: explorar   Esc: voltar");
        } else {
            const char* nome = trechoNome(paginaNome);
            char texto[128];
            snprintf(texto, sizeof texto, "%.*s", int(Cartao::trecho(nome, 30)), nome);
            escrever(texto, 120, 36, 224, Tema::texto, 1.25f);
            snprintf(texto, sizeof texto, "%llu bytes", (unsigned long long)bytes);
            escrever(texto, 120, 72, 224, Tema::destaque, 1.5f);
            dica(*trechoNome(1) ? "< > nome   Esc: voltar" : "Enter / Esc: voltar");
        }
    }
}
