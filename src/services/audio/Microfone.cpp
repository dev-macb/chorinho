#include "Microfone.h"
#include "Som.h"
#include "services/armazenamento/Cartao.h"
#include <M5Cardputer.h>
#include <core/audio/Captura.h>
#include <cerrno>
#include <fcntl.h>

namespace Microfone {
    using namespace Captura;
    static Estado atual = Estado::Fechado;
    static int arquivo = -1;
    static char caminho[48];
    static const char* mensagem;
    static uint32_t bytes, ultimoBloco, ultimaTela;
    static Espectro analise;
    static int16_t amostras[2][bloco];
    static unsigned primeiro, fila;
    static bool usar[2];

    Estado estado() { return atual; }
    bool disponivel() { return M5Cardputer.Mic.isEnabled(); }
    const char* aviso() { return mensagem; }
    const char* caminhoSalvo() { return caminho + 3; }
    unsigned segundos() { return bytes / (2 * hz); }
    const uint8_t* espectro() { return analise.barras; }
    bool monitorando() {
        return atual == Estado::Monitor || atual == Estado::Gravando || atual == Estado::Pausado;
    }

    static void finalizar(const char* erro = nullptr) {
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
            Cartao::desmontar(Cartao::Uso::Gravador);
        }
        Som::restaurarAposCaptura();
        mensagem = erro;
        atual = erro ? Estado::Erro : bytes ? Estado::Salvo : Estado::Fechado;
    }

    void encerrar() {
        if (monitorando()) finalizar();
    }

    void abrir() {
        if (monitorando()) return;
        bytes = primeiro = fila = 0;
        for (auto& b : analise.barras) b = 0;
        Som::suspenderParaCaptura();
        atual = Estado::Monitor;
        ultimoBloco = ultimaTela = millis();
        if (!M5Cardputer.Mic.begin()) finalizar("Microfone indisponível");
    }

    static const char* criarWav() {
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

    void gravar() {
        if (atual != Estado::Monitor) return;
        if (!Cartao::montar(Cartao::Uso::Gravador)) {
            finalizar("Falha ao montar o SD");
            return;
        }
        if (const char* erro = criarWav()) {
            Cartao::desmontar(Cartao::Uso::Gravador);
            finalizar(erro);
            return;
        }
        ultimoBloco = millis();
        atual = Estado::Gravando;
    }

    void alternarPausa() {
        if (atual == Estado::Gravando) atual = Estado::Pausado;
        else if (atual == Estado::Pausado) atual = Estado::Gravando;
    }

    void fechar() {
        if (monitorando()) finalizar();
        else atual = Estado::Fechado;
    }

    Atualizacao atualizar(bool analisarEspectro) {
        if (!monitorando()) return Atualizacao::Nenhuma;
        bool espectroAtualizado = false;
        auto& mic = M5Cardputer.Mic;
        // A fila do microfone libera os blocos na ordem em que foram pedidos.
        while (fila > mic.isRecording()) {
            const unsigned i = primeiro;
            primeiro ^= 1;
            --fila;
            ultimoBloco = millis();
            if (usar[i]) {
                if (write(arquivo, amostras[i], sizeof amostras[i]) != sizeof amostras[i]) {
                    finalizar("Erro de escrita no SD");
                    return Atualizacao::Encerrada;
                }
                bytes += sizeof amostras[i];
                if (bytes >= 0x7fff0000u) {
                    finalizar();
                    return Atualizacao::Encerrada;
                }
            }
            if (analisarEspectro && ultimoBloco - ultimaTela >= 60) {
                analise.analisar(amostras[i]);
                espectroAtualizado = true;
                ultimaTela = ultimoBloco;
            }
        }
        if (millis() - ultimoBloco > 1500) {
            finalizar("Sem sinal do microfone");
            return Atualizacao::Encerrada;
        }
        while (fila < 2) {
            const unsigned i = (primeiro + fila) % 2;
            usar[i] = atual == Estado::Gravando;
            if (!mic.record(amostras[i], bloco, hz)) {
                finalizar("Falha no microfone");
                return Atualizacao::Encerrada;
            }
            ++fila;
        }
        return espectroAtualizado ? Atualizacao::Espectro : Atualizacao::Nenhuma;
    }

}
