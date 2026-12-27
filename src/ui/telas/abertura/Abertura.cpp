#include "ui/Desempenho.h"
#include <config/Firmware.h>
#include "Abertura.h"
#include "Cachorro.h"
#include "ui/Tema.h"
#include <core/interface/SequenciaAbertura.h>
#include <M5Cardputer.h>

namespace {
    constexpr int margemInferior = 2;

    void desenharVersao(uint16_t fundo) {
        auto& tela = M5Cardputer.Display;
        tela.setFont(&fonts::Font0);
        tela.setTextSize(1);
        const int xVersao = (tela.width() - tela.textWidth(Firmware::versao)) / 2;
        const int yVersao = tela.height() - tela.fontHeight() - margemInferior;
        tela.fillRect(0, yVersao, tela.width(), tela.height() - yVersao, fundo);
        tela.setTextColor(Tema::titulo, fundo);
        tela.drawString(Firmware::versao, xVersao, yVersao);
    }

    void desenharBanner(uint16_t texto, uint16_t fundo) {
        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        tela.setTextColor(texto, fundo);
        tela.setFont(&fonts::Font0);
        tela.setTextSize(1);
        const int espaco = tela.fontHeight();
        // As maiúsculas da Font0 ocupam 7 das 8 linhas da fonte.
        const int alturaTitulo = tela.height() - margemInferior - 2 * espaco;
        tela.fillRect(0, 0, tela.width(), espaco, fundo);
        tela.setTextSize(5, (alturaTitulo + 0.5f) / 7);
        tela.drawString("CHORINHO", 0, espaco);

        desenharVersao(fundo);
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
        UI_COMPLETA();
        UI_TELA(atual == Etapa::Cachorro ? "abertura_animacao" : "abertura_banner");
        if (atual == Etapa::Banner) {
            desenharBanner(Tema::destaque, Tema::fundo);
        } else if (atual == Etapa::Invertido) {
            desenharBanner(Tema::fundo, Tema::destaque);
        } else {
            if (!Cachorro::iniciar()) return true;
            desenharVersao(Tema::fundo);
        }
        anterior = atual;
    }

    if (atual == Etapa::Cachorro) {
        Cachorro::atualizar(tempoDecorrido - inicioCorrida);
    }
    return false;
}
