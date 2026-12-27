#pragma once
#include "Texto.h"
#include "services/sistema/Entrada.h"
#include <core/interface/EntradaTexto.h>

namespace Menu {
    template<size_t N>
    class CampoTexto {
        uint64_t anteriores = 0;
        bool senha = false, oculto = false;
    public:
        enum Resultado { Nenhum, Alterado, Confirmar, Cancelar, Limite };
        EntradaTexto<N> entrada;
        void abrir(const char* inicial, bool sigiloso = false) {
            senha = oculto = sigiloso;
            entrada.iniciar(inicial);
            sincronizar();
        }
        // Ignora as teclas já pressionadas até serem soltas.
        void sincronizar() { anteriores = Entrada::mapa(); }
        Resultado ler() {
            const auto mapa = Entrada::mapa();
            const auto novas = mapa & ~anteriores;
            anteriores = mapa;
            if (!novas) return Nenhum;
            bool mudou = false;
            const auto fn = Entrada::estado().fn;
            for (unsigned i = 0, total = Entrada::quantidade(); i < total; ++i) {
                const auto tecla = Entrada::tecla(i);
                if (!(novas & tecla.mascara)) continue;
                const auto base = tecla.base;
                const auto c = tecla.caractere;
                if (base == Entrada::Enter) return Confirmar;
                if (base == Entrada::Tab && senha) oculto = !oculto;
                else if (base == Entrada::Backspace) entrada.apagar();
                else if (c == '`') return Cancelar;
                else if (fn) {
                    if (base == ',') entrada.esquerda();
                    else if (base == '/') entrada.direita();
                    else if (base == ';') entrada.inicio();
                    else if (base == '.') entrada.fim();
                    else continue;
                } else if (base == Entrada::Tab || c < 32 || c > 126) continue;
                else if (!entrada.inserir(char(c))) return Limite;
                mudou = true;
            }
            return mudou ? Alterado : Nenhum;
        }

        void desenhar(int y) const {
            auto& lcd = M5Cardputer.Display;
            lcd.drawRoundRect(Layout::margem, y, Layout::util, Layout::Campo::altura, Layout::raio, Tema::destaque);
            fonte(Layout::Fonte::destaque, true);
            lcd.setTextColor(Tema::texto);
            char texto[N + 1], prefixo[N + 1];
            strcpy(texto, entrada.texto());
            if (oculto) memset(texto, '*', strlen(texto));
            memcpy(prefixo, texto, entrada.cursor());
            prefixo[entrada.cursor()] = 0;
            const int largura = lcd.textWidth(prefixo);
            constexpr int inicio = Layout::margem + Layout::espaco + 1;
            constexpr int limite = Layout::largura - inicio - 14;
            const int x = largura > limite - inicio ? limite - largura : inicio;
            lcd.setClipRect(inicio - 1, y + 2, Layout::util - 2 * Layout::espaco, Layout::Campo::altura - 4);
            lcd.drawString(texto, x, y + 5);
            lcd.fillRect(x + largura, y + 4, 2, 21, Tema::titulo);
            lcd.clearClipRect();
        }
    };
}
