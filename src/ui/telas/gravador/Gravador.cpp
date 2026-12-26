#include "ui/Desempenho.h"
#include "Gravador.h"
#include "services/armazenamento/Cartao.h"
#include "ui/componentes/Texto.h"
#include <core/audio/Captura.h>
#include <core/interface/Desenho.h>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

namespace Gravador {
    using namespace Captura;
    using namespace Menu;
    enum class Estado { Fechado, Monitor, Gravando, Pausado, Salvo, Erro };
    static Estado estado = Estado::Fechado;
    static int arquivo = -1;
    static char caminho[48];
    static const char* aviso;
    static uint32_t bytes, ultimoBloco, ultimaTela;
    static Espectro espectro;
    static int16_t amostras[2][bloco];
    static unsigned primeiro, fila;
    static bool usar[2];

    bool aberto() { return estado != Estado::Fechado; }
    bool monitorando() {
        return estado == Estado::Monitor || estado == Estado::Gravando || estado == Estado::Pausado;
    }

    static void encerrar(const char* erro = nullptr) {
        M5Cardputer.Mic.end();
        fila = 0;
        if (arquivo >= 0) {
            bool ok = Captura::cabecalho(arquivo, bytes);
            if (close(arquivo)) ok = false;
            arquivo = -1;
            if (!ok) erro = "Falha ao salvar no SD";
            if (ok && !bytes) {
                remove(caminho);
                if (!erro) erro = "Gravação muito curta";
            }
            Cartao::fechar();
        }
        M5Cardputer.Speaker.begin();
        aviso = erro;
        estado = erro ? Estado::Erro : bytes ? Estado::Salvo : Estado::Fechado;
    }

    void interromper() {
        if (monitorando()) encerrar();
    }

    void abrir() {
        bytes = primeiro = fila = 0;
        for (auto& b : espectro.barras) b = 0;
        M5Cardputer.Speaker.end();
        estado = Estado::Monitor;
        ultimoBloco = ultimaTela = millis();
        if (!M5Cardputer.Mic.begin()) encerrar("Microfone indisponível");
    }

    static const char* criar() {
        if (!Cartao::montarGravador()) return "Falha ao montar o SD";
        if (!Cartao::garantirPasta("/sd/audio")) return "Falha na pasta /audio";
        for (unsigned i = 0; i < 8; ++i) {
            snprintf(caminho, sizeof caminho, "/sd/audio/REC_%08lX.wav", (unsigned long)esp_random());
            arquivo = open(caminho, O_CREAT | O_EXCL | O_WRONLY, 0666);
            if (arquivo < 0) {
                if (errno == EEXIST) continue;
                return errno == ENOSPC ? "SD sem espaço" : "Falha ao criar WAV";
            }
            if (Captura::cabecalho(arquivo, 0)) return nullptr;
            close(arquivo);
            arquivo = -1;
            remove(caminho);
            return "Falha no cabeçalho WAV";
        }
        return "Nome de arquivo em uso";
    }

    bool tratar(Acao acao) {
        if (acao == Acao::Voltar) {
            if (monitorando()) encerrar();
            else estado = Estado::Fechado;
            return true;
        }
        if (acao != Acao::Confirmar) return false;
        if (!monitorando()) abrir();
        else if (estado == Estado::Monitor) {
            if (const char* erro = criar()) {
                Cartao::fechar();
                encerrar(erro);
            } else {
                ultimoBloco = millis();
                estado = Estado::Gravando;
            }
        } else estado = estado == Estado::Gravando ? Estado::Pausado : Estado::Gravando;
        return true;
    }

    static void painel(bool telaLimpa = false) {
        static uint8_t alturas[bandas];
        static unsigned ultimoSegundo;
#ifdef CHORINHO_MEDIR_UI
        if (!telaLimpa && bytes / (2 * hz) == ultimoSegundo &&
            !memcmp(alturas, espectro.barras, sizeof alturas)) return;
#endif
        UI_PARCIAL();
        auto& lcd = M5Cardputer.Display;
        lcd.startWrite();
        for (unsigned i = 0; i < bandas; ++i) {
            const int h = espectro.barras[i];
            if (telaLimpa) {
                // O fundo ja foi limpo pelo menu. Falta a marca mesmo em silencio.
                if (h) lcd.fillRect(9 + 8 * i, 105 - h, 6, h, Tema::destaque);
                lcd.fillRect(9 + 8 * i, 103 - h, 6, 2, Tema::titulo);
            } else {
                Desenho::atualizarBarra(alturas[i], h, [i](int base, int altura, Desenho::Faixa faixa) {
                    const auto cor = faixa == Desenho::Faixa::Marca ? Tema::titulo :
                                     faixa == Desenho::Faixa::Corpo ? Tema::destaque : Tema::fundo;
                    M5Cardputer.Display.fillRect(9 + 8 * i, 105 - base - altura, 6, altura, cor);
                });
            }
            alturas[i] = h;
        }
        const unsigned seg = bytes / (2 * hz);
        if (telaLimpa || seg != ultimoSegundo) {
            char tempo[24];
            snprintf(tempo, sizeof tempo, "%02u:%02u", seg / 60, seg % 60);
            if (!telaLimpa) lcd.fillRect(136, 26, 100, 25, Tema::fundo);
            escrever(tempo, 186, 28, 96, Tema::texto, Layout::Fonte::destaque);
            ultimoSegundo = seg;
        }
        lcd.endWrite();
    }

    bool atualizar(bool visivel) {
        if (!monitorando()) return false;
        auto& mic = M5Cardputer.Mic;
        // A fila do microfone libera os blocos na ordem em que foram pedidos.
        while (fila > mic.isRecording()) {
            const unsigned i = primeiro;
            primeiro ^= 1;
            --fila;
            ultimoBloco = millis();
            if (usar[i]) {
                if (write(arquivo, amostras[i], sizeof amostras[i]) != sizeof amostras[i]) {
                    encerrar("Erro de escrita no SD");
                    return true;
                }
                bytes += sizeof amostras[i];
                if (bytes >= 0x7fff0000u) {
                    encerrar();
                    return true;
                }
            }
            if (visivel && ultimoBloco - ultimaTela >= 60) {
                espectro.analisar(amostras[i]);
                painel();
                ultimaTela = ultimoBloco;
            }
        }
        if (millis() - ultimoBloco > 1500) {
            encerrar("Sem sinal do microfone");
            return true;
        }
        while (fila < 2) {
            const unsigned i = (primeiro + fila) % 2;
            usar[i] = estado == Estado::Gravando;
            if (!mic.record(amostras[i], bloco, hz)) {
                encerrar("Falha no microfone");
                return true;
            }
            ++fila;
        }
        return false;
    }

    void desenhar() {
        UI_TELA(estado == Estado::Gravando ? "gravando" : estado == Estado::Pausado ? "gravador_pausa" :
                estado == Estado::Monitor ? "microfone" : "gravador_resultado");
        Menu::cabecalho("Gravador");
        if (!monitorando()) {
            const bool salvo = estado == Estado::Salvo;
            Menu::centralizar(salvo ? "Gravação salva" : aviso, 43, salvo ? Tema::ativo : Tema::perigo, 1.35f);
            if (salvo) Menu::centralizar(caminho + 3, 76, Tema::texto);
            dica(salvo ? "Enter: nova   Esc: voltar" : "Enter: tentar de novo   Esc: voltar");
            return;
        }
        const bool gravando = estado == Estado::Gravando;
        const bool pausa = estado == Estado::Pausado;
        escrever(gravando ? "Gravando" : pausa ? "Pausado" : "Microfone", 68, 30, 120,
                 gravando ? Tema::perigo : Tema::texto, Layout::Fonte::titulo);
        painel(true);
        dica(gravando ? "Enter: pausar   Esc: salvar" : pausa ? "Enter: retomar   Esc: salvar" :
             "Enter: gravar   Esc: voltar");
    }
}
