#include "ui/Desempenho.h"
#include "Lista.h"
#include "config/Preferencias.h"
#include <core/interface/Rolagem.h>

namespace Menu {
    // O rótulo pode vir de uma variável local ou de uma página do cartão SD.
    static struct {
        char nome[256];
        int y, largura;
        Rolagem::Rotulo movimento;
        bool documento;
    } rotulo;

    void pararRolagemLista() {
        rotulo.movimento.parar();
    }

    void iniciarRolagemLista(const char* nome, int y, int largura, int excesso, bool documento) {
        snprintf(rotulo.nome, sizeof rotulo.nome, "%s", nome);
        rotulo.y = y;
        rotulo.largura = largura;
        rotulo.documento = documento;
        rotulo.movimento.preparar(millis(), excesso);
        atualizarRolagemLista();
    }

    void atualizarRolagemLista() {
        auto& movimento = rotulo.movimento;
        if (movimento.parado() || !movimento.mudou(millis(), Config::atual().passoMs)) return;
        const int x = movimento.deslocamentoX();
        UI_PARCIAL();

        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        tela.setClipRect(Layout::Lista::texto, rotulo.y, rotulo.largura, Layout::Fonte::alturaDestaque);
        fonte(Layout::Fonte::destaque, rotulo.documento);
        tela.setTextColor(Tema::destaque, Tema::fundo);
        tela.drawString(rotulo.nome, Layout::Lista::texto - x, rotulo.y);
        tela.clearClipRect();
        fonte();
        tela.setTextColor(Tema::dica);
        tela.endWrite();
    }
}
