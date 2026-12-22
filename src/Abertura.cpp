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
        constexpr int margemInferior = 2;
        tela.setFont(&fonts::Font0);
        tela.setTextSize(1);
        const int espaco = tela.fontHeight();
        const int xVersao = (tela.width() - tela.textWidth(Tema::versao)) / 2;
        const int yVersao = tela.height() - espaco - margemInferior;

        // As maiúsculas da Font0 ocupam 7 das 8 linhas da fonte.
        const int alturaTitulo = yVersao - espaco;
        tela.fillRect(0, 0, tela.width(), espaco, fundo);
        tela.setTextSize(5, (alturaTitulo + 0.5f) / 7);
        tela.drawString("CHORINHO", 0, espaco);

        tela.setTextSize(1);
        tela.fillRect(0, yVersao, tela.width(), tela.height() - yVersao, fundo);
        tela.setTextColor(Tema::titulo, fundo);
        tela.drawString(Tema::versao, xVersao, yVersao);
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
