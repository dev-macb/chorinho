#pragma once
#include "MenuPrincipal.h"
#include <stdint.h>

namespace Diagnostico {
    enum Item { Teclado, Tela, Audio, EnergiaLed, Radios, Armazenamento, Total };
    enum class AcaoTeste { Nenhuma, Redesenhar, Som, Led, Consultar };

    struct Estado {
        bool aberto = false;
        bool detalhe = false;
        Item item = Teclado;
        unsigned cor = 0;
        static constexpr unsigned cores = 7;
        static constexpr unsigned colunas = 14, linhas = 4;
        uint64_t pressionadas = 0, vistas = 0;
        bool soltou = false;

        void abrir() { *this = Estado{}; aberto = true; }
        bool testando(Item valor) const { return aberto && detalhe && item == valor; }

        bool teclado(uint64_t mapa) {
            if (!testando(Teclado)) return false;
            // Desconsidera o Enter que abriu o teste e reserva Esc para sair.
            if (!soltou) {
                soltou = !mapa;
                return false;
            }
            mapa &= ~uint64_t(1);
            if (mapa == pressionadas) return false;
            pressionadas = mapa;
            vistas |= mapa;
            return true;
        }

        AcaoTeste aplicar(Menu::Acao a, bool ocupado = false) {
            using Menu::Acao;
            using R = AcaoTeste;
            if (!aberto) return R::Nenhuma;
            if (a == Acao::Voltar) {
                if (detalhe) detalhe = false;
                else if (!ocupado) aberto = false;
                else return R::Nenhuma;
            } else if (testando(Tela)) {
                if (a != Acao::Esquerda && a != Acao::Direita && a != Acao::Confirmar)
                    return R::Nenhuma;
                cor = (cor + (a == Acao::Esquerda ? cores - 1 : 1)) % cores;
            } else if (detalhe) return R::Nenhuma;
            else if (a == Acao::Cima || a == Acao::Baixo)
                item = Item((item + (a == Acao::Cima ? Total - 2 : 2)) % Total);
            else if (a == Acao::Esquerda || a == Acao::Direita)
                item = Item(item ^ 1);
            else if (a == Acao::Confirmar) {
                if (item == EnergiaLed) return R::Led;
                if (item == Audio) return R::Som;
                if (item == Armazenamento) return ocupado ? R::Nenhuma : R::Consultar;
                if (item == Teclado || item == Tela) {
                    detalhe = true;
                    cor = 0;
                    pressionadas = vistas = 0;
                    soltou = false;
                }
            } else return R::Nenhuma;
            return R::Redesenhar;
        }
    };
}
