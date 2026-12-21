#include "Abertura.h"
#include "Cachorro.h"
#include "Tema.h"
#include <SequenciaAbertura.h>
#include <M5Cardputer.h>

namespace {
    void desenharBanner(uint16_t texto, uint16_t fundo) {
        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        tela.setTextColor(texto, fundo);
        tela.setTextSize(5, 16);
        tela.drawString("CHORINHO", 0, 0);

        // Aproveita a faixa vazia abaixo das letras para o rodapé.
        constexpr int margemInferior = 2;
        tela.setTextSize(1);
        const int x = (tela.width() - tela.textWidth(Tema::versao)) / 2;
        const int y = tela.height() - tela.fontHeight() - margemInferior;
        tela.fillRect(0, y, tela.width(), tela.height() - y, fundo);
        tela.drawString(Tema::versao, x, y);
        tela.endWrite();
    }
}

bool Abertura::atualizar(uint32_t tempoDecorrido) {
    static Etapa anterior = Etapa::Concluida;
    const Etapa atual = etapaEm(tempoDecorrido);

    if (atual == Etapa::Concluida) {
        if (anterior == Etapa::Cachorro) Cachorro::finalizar();
        return true;
    }

    if (atual != anterior) {
        if (atual == Etapa::Banner) {
            desenharBanner(Tema::destaque, Tema::fundo);
        } else if (atual == Etapa::Invertido) {
            desenharBanner(Tema::fundo, Tema::destaque);
        } else if (!Cachorro::iniciar()) {
            return true;
        }
        anterior = atual;
    }

    if (atual == Etapa::Cachorro) {
        Cachorro::atualizar(tempoDecorrido - inicioCorrida);
    }
    return false;
}
