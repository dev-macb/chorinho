#include "Carrossel.h"
#include "ui/componentes/DesenhoIcone.h"
#include "ui/componentes/Texto.h"

namespace Menu {
    static_assert(sizeof(Icones::categorias) / sizeof(Icones::categorias[0]) == quantidade,
                  "Cada categoria precisa de um ícone");

    static void desenharCategoria(size_t indice, int centro, bool selecionada) {
        const int escala = selecionada ? 4 : 2;
        const auto cor = selecionada ? Tema::destaque : Tema::secundario;
        desenharMapa(Icones::categorias[indice], centro - 8 * escala, 57 - 8 * escala, escala, cor);
        if (selecionada) {
            escrever(nomes[indice], centro, 92, 100, Tema::titulo, Layout::Fonte::titulo);
        } else {
            escrever(nomes[indice], centro, 94, 64, Tema::secundario);
        }
    }

    void desenharPrincipal(const Estado& estado) {
        auto& tela = M5Cardputer.Display;
        desenharCategoria(estado.anterior(), 34, false);
        desenharCategoria(estado.categoria(), Layout::centro, true);
        desenharCategoria(estado.proxima(), Layout::largura - 34, false);

        for (int lado : {-1, 1}) {
            const int x = Layout::centro + lado * 41;
            tela.drawLine(x, 57, x - lado * 5, 52, Tema::destaque);
            tela.drawLine(x, 57, x - lado * 5, 62, Tema::destaque);
        }
        const int linhaPaginacao = tela.height() - Layout::margem;
        for (size_t i = 0; i < quantidade; ++i) {
            const int x = Layout::centro + (int(i) - int(quantidade / 2)) * 14;
            if (i == estado.categoria()) {
                tela.fillRoundRect(x - 5, linhaPaginacao - 2, 11, 5, 2, Tema::destaque);
            } else {
                tela.fillCircle(x, linhaPaginacao, 2, Tema::secundario);
            }
        }
    }
}
