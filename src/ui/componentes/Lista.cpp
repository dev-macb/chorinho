#include "Lista.h"
#include "config/Preferencias.h"
#include <core/Rolagem.h>

namespace Menu {
    // O rótulo pode vir de uma variável local ou de uma página do cartão SD.
    static struct {
        char nome[256];
        int y, largura, excesso, anterior;
        uint32_t inicio;
        bool documento;
    } rotulo;

    void pararRolagemLista() {
        rotulo.excesso = 0;
    }

    void iniciarRolagemLista(const char* nome, int y, int largura, int excesso, bool documento) {
        snprintf(rotulo.nome, sizeof rotulo.nome, "%s", nome);
        rotulo.y = y;
        rotulo.largura = largura;
        rotulo.excesso = excesso;
        rotulo.documento = documento;
        rotulo.inicio = millis();
        rotulo.anterior = -1;
        atualizarRolagemLista();
    }

    void atualizarRolagemLista() {
        if (!rotulo.excesso) return;
        const int x = Rolagem::deslocamento(millis() - rotulo.inicio, rotulo.excesso, Config::atual().passoMs);
        if (x == rotulo.anterior) return;
        rotulo.anterior = x;

        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        tela.setClipRect(39, rotulo.y, rotulo.largura, 18);
        tela.setFont(rotulo.documento ? &fonts::efontJA_12 : &fonts::efontJA_12_b);
        tela.setTextSize(1.5f);
        tela.setTextColor(Tema::destaque, Tema::fundo);
        tela.drawString(rotulo.nome, 39 - x, rotulo.y);
        tela.clearClipRect();
        tela.setFont(&fonts::efontJA_12_b);
        tela.setTextSize(1);
        tela.setTextColor(Tema::dica);
        tela.endWrite();
    }
}
