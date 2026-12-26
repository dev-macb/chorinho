#pragma once
#include <stdint.h>

namespace Bloqueio {
    // Os quatro primeiros têm ícone à esquerda da hora, nesta ordem.
    enum class Item : uint8_t { Sd, Relogio, Bluetooth, Wifi, Baixa, Carregando, Livre };
    constexpr unsigned totalItens = unsigned(Item::Livre);
    constexpr unsigned totalIcones = unsigned(Item::Baixa);

    // Estado do aparelho no momento do desenho.
    struct Sinais {
        bool sd, operando, relogio, bluetooth, wifi, carregando;
        int nivel; // -1 para bateria indisponível
        bool indicioCarga;
    };

    // Entra em 15% e só sai em 20% ou ao carregar. Leitura inválida mantém o estado.
    inline bool bateriaBaixa(bool anterior, int nivel, bool carregando) {
        if (carregando) return false;
        return nivel < 0 ? anterior : nivel < (anterior ? 20 : 16);
    }

    // Pilha de notificações com rodízio. A mais recente fica no índice zero.
    class Pilha {
        Item lista[totalItens] = {};
        unsigned total = 0;
        bool nova[totalItens] = {};
        uint32_t chegada[totalItens] = {}, vez[totalItens] = {};
        uint32_t ordem = 0, turno = 0, inicioCena = 0;
        unsigned desdeBaixa = 0;

    public:
        unsigned quantidade() const { return total; }

        bool ativa(Item item) const {
            for (unsigned i = 0; i < total; ++i) if (lista[i] == item) return true;
            return false;
        }

        void definir(Item item, bool ligada) {
            if (ativa(item) == ligada) return;
            const unsigned n = unsigned(item);
            if (ligada) {
                for (unsigned i = total++; i > 0; --i) lista[i] = lista[i - 1];
                lista[0] = item;
                nova[n] = true;
                chegada[n] = ++ordem;
            } else {
                unsigned i = 0;
                while (lista[i] != item) ++i;
                for (--total; i < total; ++i) lista[i] = lista[i + 1];
                nova[n] = false;
            }
        }

        // Ordem: a nova mais recente, bateria baixa a cada duas cenas, quem espera há mais tempo.
        Item proxima(Item atual) const {
            for (unsigned i = 0; i < total; ++i)
                if (lista[i] != atual && nova[unsigned(lista[i])]) return lista[i];
            Item escolhida = Item::Livre;
            for (unsigned i = 0; i < total; ++i) {
                const Item item = lista[i];
                if (item == atual) continue;
                if (item == Item::Baixa && desdeBaixa >= 2) return item;
                if (escolhida == Item::Livre || vez[unsigned(item)] < vez[unsigned(escolhida)])
                    escolhida = item;
            }
            return escolhida;
        }

        void iniciarCena() { inicioCena = ordem; }

        // A vez só conta quando o ciclo começa. Entrada interrompida volta a disputar.
        void contarVez(Item item) {
            if (item != Item::Livre) {
                nova[unsigned(item)] = false;
                vez[unsigned(item)] = ++turno;
            }
            desdeBaixa = item == Item::Baixa ? 0 : desdeBaixa + 1;
        }

        // Diz se a cena deve terminar assim que fechar o ciclo.
        bool pedeTroca(Item atual, float segundos) const {
            for (unsigned i = 0; i < total; ++i) {
                const unsigned n = unsigned(lista[i]);
                if (lista[i] != atual && nova[n] && chegada[n] > inicioCena) return true;
            }
            if (atual == Item::Livre) return total && segundos >= 8;
            return !ativa(atual) || segundos >= 10;
        }
    };
}
