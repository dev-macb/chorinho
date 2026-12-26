#include "Reprodutor.h"
#include "services/armazenamento/Cartao.h"
#include <M5Cardputer.h>
#include <core/audio/Wav.h>
#include <core/audio/Mp3.h>
#include <algorithm>

namespace Reprodutor {
    static constexpr int canal = 3;
    static FILE* arquivo;
    static unsigned hz, canais, bits;
    static uint64_t lidos, total; // Quadros PCM, independentemente do formato.
    static bool mp3, fim;
    static bool pausado;
    static const char* aviso;

    // Cada bloco permanece válido até o alto-falante liberar sua posição na fila.
    static int16_t blocos[2][4096];
    static unsigned proximo;
    static bool aguardando;

    bool tocando() { return arquivo && !pausado; }
    const char* erro() { return aviso; }
    const char* estado() { return pausado ? "Pausado" : arquivo ? "Reproduzindo" : "Concluído"; }
    unsigned segundos() { return hz ? lidos / hz : 0; }
    unsigned duracao() { return hz ? total / hz : 0; }
    unsigned progresso() {
        if (fim) return 100;
        return total ? std::min<uint64_t>(100, lidos * 100 / total) : Mp3::progresso();
    }

    void parar() {
        if (arquivo) {
            M5Cardputer.Speaker.stop(canal);
            Mp3::fechar();
            fclose(arquivo);
            arquivo = nullptr;
        }
        pausado = false;
    }

    static void falhar(const char* mensagem) {
        parar();
        aviso = mensagem;
    }

    void iniciar() {
        parar();
        aviso = nullptr;
        fim = false;
        total = 0;
        hz = 0;
        lidos = 0;
        aguardando = true;
        arquivo = Cartao::abrirLeitura();
        if (!arquivo) return falhar("Erro ao abrir arquivo");
        mp3 = Mp3::aceita(Cartao::dados().atual().nome);
        if (mp3) {
            bits = 16;
            if (!Mp3::abrir(arquivo, hz, canais, total)) return falhar("Falha ao abrir MP3");
        } else {
            Wav::Faixa faixa{};
            if (!Wav::ler(arquivo, faixa)) return falhar("WAV inválido ou incompatível");
            hz = faixa.hz;
            canais = faixa.canais;
            bits = faixa.bits;
            total = faixa.bytes / faixa.quadro();
        }
        if (!M5Cardputer.Speaker.begin()) falhar("Áudio indisponível");
    }

    void pausar() {
        if (arquivo) pausado = true;
    }

    void alternar() {
        if (!arquivo) iniciar();
        else pausado = !pausado;
    }

    bool atualizar() {
        if (!tocando()) return false;
        auto& som = M5Cardputer.Speaker;
        const auto fila = som.isPlaying(canal);
        if (fila >= 2 || (aguardando && fila)) return false;
        aguardando = false;
        if (fim) {
            if (fila) return false;
            parar();
            return true;
        }
        const auto anterior = segundos();
        const unsigned quadro = canais * (bits / 8);
        const unsigned limite = std::min<unsigned>(sizeof blocos[0] / quadro, hz / 20);
        auto* bloco = blocos[proximo];
        unsigned n;
        if (mp3) {
            n = Mp3::ler(bloco, limite);
            if (ferror(arquivo) || (!n && !lidos)) {
                falhar("Erro de leitura do MP3");
                return true;
            }
            if (n < limite) {
                fim = true;
                total = lidos + n;
                if (!n) return false;
            }
        } else {
            n = std::min<uint64_t>(limite, total - lidos);
            if (fread(bloco, quadro, n, arquivo) != n) {
                falhar("Erro de leitura do SD");
                return true;
            }
            fim = lidos + n == total;
        }
        const bool stereo = canais == 2;
        const bool ok = bits == 16
            ? som.playRaw(bloco, n * canais, hz, stereo, 1, canal)
            : som.playRaw(reinterpret_cast<uint8_t*>(bloco), n * canais, hz, stereo, 1, canal);
        if (!ok) {
            falhar("Falha na reprodução");
            return true;
        }
        proximo ^= 1;
        lidos += n;
        return anterior != segundos();
    }
}
