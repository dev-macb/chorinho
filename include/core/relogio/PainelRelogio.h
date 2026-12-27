#pragma once
#include "Tempo.h"
#include <core/interface/Acao.h>

namespace Tempo {
    enum class Pagina { Fechado, Lista, Alarmes, Cronometro, Timer, Pomodoro, EditarAlarme, EditarCiclo };
    enum class Pedido { Nenhum, Desenhar, SalvarAlarme, SalvarCiclo };
    struct Painel {
        Pagina pagina = Pagina::Fechado;
        int linha = 0, alarme = 0, campo = 0;
        Preferencias rascunho;
        const char* erro = nullptr;

        static int circular(int atual, int passo, int total) { return (atual + passo + total) % total; }
        void abrir() {
            *this = Painel{};
            pagina = Pagina::Lista;
            linha = 1; // A linha 0 é Voltar.
        }
        void voltar() {
            if (pagina == Pagina::EditarAlarme) pagina = Pagina::Alarmes;
            else if (pagina == Pagina::EditarCiclo) pagina = Pagina::Pomodoro;
            else if (pagina == Pagina::Lista) pagina = Pagina::Fechado;
            else pagina = Pagina::Lista;
            campo = 0;
            erro = nullptr;
        }

        Pedido aplicar(Menu::Acao acao, Motor& m, uint64_t agora) {
            using A = Menu::Acao;
            using P = Pagina;
            const int vertical = acao == A::Cima ? 1 : acao == A::Baixo ? -1 : 0;
            const int horizontal = acao == A::Direita ? 1 : acao == A::Esquerda ? -1 : 0;
            const bool enter = acao == A::Confirmar;
            if (pagina == P::Fechado) return Pedido::Nenhum;
            if (acao == A::Voltar) { voltar(); return Pedido::Desenhar; }
            erro = nullptr;
            if (pagina == P::Lista || pagina == P::Alarmes) {
                const bool lista = pagina == P::Lista;
                int& pos = lista ? linha : alarme;
                if (vertical) pos = circular(pos, -vertical, lista ? 5 : quantidade + 1);
                else if (!enter) return Pedido::Nenhum;
                else if (!pos) voltar();
                else if (lista) {
                    constexpr P paginas[] = {P::Fechado, P::Alarmes, P::Cronometro, P::Timer, P::Pomodoro};
                    pagina = paginas[linha];
                    alarme = 1;
                    campo = pagina == P::Timer ? 1 : 0;
                } else {
                    rascunho = m.config;
                    pagina = P::EditarAlarme;
                    campo = 0;
                }
            } else if (pagina == P::EditarAlarme) {
                auto& a = rascunho.alarmes[alarme - 1];
                if (horizontal) campo = circular(campo,horizontal,10);
                else if (vertical) {
                    if (!campo) a.ativo ^= 1;
                    else if (campo == 1) a.hora = circular(a.hora,vertical,24);
                    else if (campo == 2) a.minutos = circular(a.minutos,vertical,60);
                    else a.dias ^= 1u << ((campo - 2) % 7);
                } else if (enter) {
                    if (!a.dias) erro = "Selecione ao menos um dia";
                    else return Pedido::SalvarAlarme;
                } else return Pedido::Nenhum;
            } else if (pagina == P::EditarCiclo) {
                const int passo = vertical ? vertical : horizontal;
                if (passo) rascunho.foco = 1 + circular(rascunho.foco - 1, passo, 90);
                else if (enter) return Pedido::SalvarCiclo;
                else return Pedido::Nenhum;
            } else {
                auto& c = pagina == P::Timer ? m.timer : pagina == P::Cronometro ? m.cronometro : m.pomodoro;
                if (enter) {
                    if (pagina == P::Timer && !m.duracao) erro = "Defina uma duração";
                    else c.alternar(agora);
                } else if (acao == A::Zerar && pagina != P::Pomodoro) {
                    c.zerar();
                    if (pagina == P::Timer) {
                        m.duracao = 0;
                        campo = 1;
                    }
                } else if (acao == A::ReiniciarCiclo && pagina == P::Pomodoro) {
                    c.zerar();
                } else if (pagina == P::Timer && !c.rodando && !c.acumulado && (horizontal || vertical)) {
                    if (horizontal) campo = circular(campo,horizontal,3);
                    else {
                        constexpr int unidades[] = {3600,60,1};
                        const int unidade = unidades[campo];
                        const int limite = campo ? 60 : 24;
                        const int antes = m.duracao / unidade % limite;
                        m.duracao += (circular(antes,vertical,limite) - antes) * unidade;
                    }
                } else if (pagina == P::Pomodoro && acao == A::Configurar && !c.rodando &&
                           !c.acumulado) {
                    rascunho = m.config;
                    pagina = P::EditarCiclo;
                    campo = 0;
                } else return Pedido::Nenhum;
            }
            return Pedido::Desenhar;
        }
    };
}
