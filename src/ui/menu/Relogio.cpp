#include "Relogio.h"
#include "services/Tempo.h"
#include "services/Relogio.h"
#include "ui/componentes/Lista.h"
#include <core/PainelRelogio.h>
#include <cstdio>

namespace FerramentaRelogio {
    using namespace Tempo;
    using Menu::Acao;
    using Menu::escrever;
    using Menu::cabecalho;
    using Menu::dica;
    using P = Pagina;
    static Painel painel;
    static uint64_t proxima;

    static bool horaDefinida;

    void abrir() { painel.abrir(); }

    bool aberta() { return painel.pagina != P::Fechado; }

    bool tratar(Acao acao) {
        const auto pedido = painel.aplicar(acao,motor,agora());
        if (pedido == Pedido::Nenhum) return false;
        if (pedido == Pedido::SalvarAlarme || pedido == Pedido::SalvarCiclo) {
            if (!salvar(painel.rascunho)) painel.erro = "Falha ao salvar";
            else {
                if (pedido == Pedido::SalvarAlarme) {
                    const int indice = painel.alarme - 1;
                    motor.soneca[indice] = 0;
                    motor.ultimoDia[indice] = 0;
                    tm data = {};
                    if (Relogio::ler(data) && motor.config.alarmes[indice].coincide(data))
                        motor.ultimoDia[indice] = (data.tm_year + 1900) * 366 + data.tm_yday;
                }
                painel.voltar();
            }
        }
        return true;
    }

    static void horaAtual() {
        M5Cardputer.Display.fillRect(150,0,90,20,Tema::fundo);
        tm data = {};
        char hora[12];
        horaDefinida = Relogio::ler(data);
        if (horaDefinida) strftime(hora,sizeof hora,"%H:%M:%S",&data);
        escrever(horaDefinida ? hora : "Sem hora",192,3,76,horaDefinida ? Tema::texto : Tema::titulo);
    }

    static void lista() {
        static_assert(quantidade + 1 == Menu::linhasVisiveis, "Alarmes devem caber em uma tela");
        const bool alarmes = painel.pagina == P::Alarmes;
        cabecalho(alarmes ? "Alarmes" : "Relógio");
        horaAtual();
        constexpr const char* nomes[] = {"Voltar","Alarmes","Cronômetro","Temporizador","Pomodoro"};
        constexpr Icones::Simbolo icones[] = {Icones::Voltar,Icones::Alarme,Icones::Cronometro,
                                             Icones::Timer,Icones::Pomodoro};
        const unsigned atual = alarmes ? painel.alarme : painel.linha;
        const unsigned total = alarmes ? quantidade + 1 : sizeof nomes / sizeof *nomes;
        const auto inicio = Menu::inicioLista(atual);
        for (unsigned i = inicio; i < total && i < inicio + Menu::linhasVisiveis; ++i) {
            char texto[32], status[16];
            if (alarmes && i) {
                const auto& a = motor.config.alarmes[i-1];
                snprintf(texto,sizeof texto,"%u  %02u:%02u",i,unsigned(a.hora),unsigned(a.minutos));
                const bool adiado = motor.soneca[i-1] != 0;
                Menu::linhaLista(i-inicio, i == atual, Icones::Alarme, texto,
                    adiado ? "Soneca" : !a.ativo ? "Desligado" : !horaDefinida ? "Sem hora" :
                    a.dias == 127 ? "Diário" : "Ligado", a.ativo && (horaDefinida || adiado));
            } else {
                status[0] = 0;
                bool ativo = false;
                if (i == 1) {
                    unsigned ativos = 0;
                    for (const auto& a : motor.config.alarmes) ativos += a.ativo;
                    ativo = horaDefinida && ativos;
                    if (!horaDefinida) strcpy(status,"Ajustar hora");
                    else snprintf(status,sizeof status,"%u/%u",ativos,quantidade);
                } else if (i > 1) {
                    const auto& c = i == 2 ? motor.cronometro : i == 3 ? motor.timer : motor.pomodoro;
                    ativo = c.rodando;
                    if (c.rodando) strcpy(status,"Ativo");
                    else if (c.acumulado) strcpy(status,"Pausado");
                }
                Menu::linhaLista(i-inicio, i == atual, icones[i], nomes[i], *status ? status : nullptr, ativo);
            }
        }
        Menu::rolagemLista(inicio,total);
        if (!atual) dica("Enter / Esc: voltar");
        else if (!horaDefinida && (alarmes || atual == 1)) dica("Ajuste em Sistema > Data e Hora");
        else if (alarmes) dica("Enter: editar   Esc: voltar");
        else dica("Enter: abrir   Esc: voltar");
    }

    static void numero(int valor, int x, int y, bool foco, float escala = 2.5f) {
        char texto[16];
        snprintf(texto,sizeof texto,"%02d",valor);
        escrever(texto,x,y,52,foco ? Tema::destaque : Tema::texto,escala);
    }

    static void editor() {
        const int campo = painel.campo;
        if (painel.pagina == P::EditarAlarme) {
            const auto& a = painel.rascunho.alarmes[painel.alarme-1];
            char titulo[20];
            snprintf(titulo,sizeof titulo,"Alarme %d",painel.alarme);
            cabecalho(titulo);
            escrever(a.ativo ? "Ligado" : "Desligado",56,39,89,campo == 0 ? Tema::destaque :
                     a.ativo ? Tema::ativo : Tema::secundario,1.5f);
            numero(a.hora,136,28,campo == 1,3);
            escrever(":",164,28,12,Tema::secundario,3);
            numero(a.minutos,192,28,campo == 2,3);
            constexpr const char* dias[] = {"Seg","Ter","Qua","Qui","Sex","Sáb","Dom"};
            for (int i = 0; i < 7; ++i) {
                const bool ligado = a.dias & (1 << ((i + 1) % 7));
                if (campo == 3+i) M5Cardputer.Display.drawRoundRect(9+32*i,69,30,22,3,Tema::destaque);
                escrever(dias[i],24+32*i,74,26,ligado ? Tema::ativo : Tema::secundario);
            }
        } else {
            cabecalho("Pomodoro");
            escrever("Duração do foco",120,29,220,Tema::secundario,1.25f);
            char valor[16];
            snprintf(valor,sizeof valor,"%u min",unsigned(painel.rascunho.foco));
            escrever(valor,120,51,160,Tema::destaque,2.75f);
            escrever("<",26,56,24,Tema::secundario,2);
            escrever(">",214,56,24,Tema::secundario,2);
        }
        const auto ajuda = painel.pagina == P::EditarAlarme ?
            "Esq/Dir: campo   Cima/Baixo: ajustar" : "Setas: ajustar";
        escrever(painel.erro ? painel.erro : ajuda,120,102,224,painel.erro ? Tema::perigo : Tema::secundario);
        dica("Enter: salvar   Esc: cancelar");
    }

    static void cronometro(uint64_t passou) {
        const auto segundos = passou / segundo;
        char texto[32];
        snprintf(texto,sizeof texto,"%02u:%02u:%02u.%u",unsigned(segundos/3600),
                 unsigned(segundos/60%60),unsigned(segundos%60),unsigned(passou/100%10));
        escrever(texto,120,46,224,Tema::destaque,3.25f);
    }

    static void contagem(uint64_t t) {
        const bool crono = painel.pagina == P::Cronometro;
        const bool pom = painel.pagina == P::Pomodoro;
        const auto& c = crono ? motor.cronometro : pom ? motor.pomodoro : motor.timer;
        const auto passou = c.decorrido(t);
        const bool inicial = !c.rodando && !passou;
        const auto total = pom ? motor.config.foco*minuto : motor.duracao*segundo;
        const auto segundos = crono ? passou/segundo : passou >= total ? 0 : (total-passou+999)/segundo;
        cabecalho(crono ? "Cronômetro" : pom ? "Pomodoro" : "Temporizador");
        escrever(c.rodando ? "Ativo" : inicial ? "Pronto" : "Pausado",198,4,68,c.rodando ? Tema::ativo : Tema::secundario);
        char texto[48];
        if (pom) {
            escrever("Foco",120,26,222,Tema::secundario,1.25f);
            snprintf(texto,sizeof texto,"%02u:%02u",unsigned(segundos/60),unsigned(segundos%60));
            escrever(texto,120,42,220,Tema::destaque,3.5f);
        } else if (crono) {
            escrever("Horas / minutos / segundos",120,27,224,Tema::secundario);
            cronometro(passou);
        } else {
            for (int i = 0; i < 3; ++i) {
                const int x = 54+i*66;
                const int valor = i == 0 ? segundos/3600 : i == 1 ? segundos/60%60 : segundos%60;
                escrever(i == 0 ? "h" : i == 1 ? "min" : "s",x,27,44,Tema::secundario);
                numero(valor,x,43,!inicial || painel.campo == i,3.25f);
                if (inicial && painel.campo == i)
                    M5Cardputer.Display.drawFastHLine(x-20,82,40,Tema::titulo);
                if (i < 2) escrever(":",x+33,43,14,Tema::secundario,3);
            }
        }
        if (!crono && total) {
            auto& lcd = M5Cardputer.Display;
            lcd.fillRect(20,87,200,4,Tema::secundario);
            const unsigned n = passou >= total ? 200 : unsigned(passou*200/total);
            if (n) lcd.fillRect(20,87,n,4,Tema::destaque);
        }
        const char* ajuda = "Z: zerar";
        if (pom) ajuda = inicial ? "C: ajustar duração" : "R: reiniciar foco";
        else if (!crono && inicial) ajuda = "Setas: ajustar   Z: zerar";
        escrever(painel.erro ? painel.erro : ajuda,120,100,224,painel.erro ? Tema::perigo : Tema::secundario);
        dica(c.rodando ? "Enter: pausar   Esc: voltar" : inicial ? "Enter: iniciar   Esc: voltar" :
             "Enter: retomar   Esc: voltar");
    }

    void desenhar() {
        const auto t = agora();
        proxima = t + (painel.pagina == P::Cronometro ? 100 : 1000);
        if (painel.pagina == P::Lista || painel.pagina == P::Alarmes) lista();
        else if (painel.pagina == P::EditarAlarme || painel.pagina == P::EditarCiclo) editor();
        else contagem(t);
    }

    void atualizar() {
        if (!aberta()) return;
        const auto t = agora();
        if (t < proxima) return;
        proxima = t + 1000;
        auto& lcd = M5Cardputer.Display;
        if (painel.pagina == P::Lista || painel.pagina == P::Alarmes) {
            const bool anterior = horaDefinida;
            horaAtual();
            if (horaDefinida != anterior) {
                lcd.fillRect(0,21,lcd.width(),lcd.height()-21,Tema::fundo);
                lista();
            }
        } else if (painel.pagina == P::Cronometro && motor.cronometro.rodando) {
            const auto passou = motor.cronometro.decorrido(t);
            proxima = t + 100 - passou % 100;
            lcd.startWrite();
            lcd.fillRect(6,45,228,43,Tema::fundo);
            cronometro(passou);
            lcd.endWrite();
        } else if ((painel.pagina == P::Timer && motor.timer.rodando) ||
                   (painel.pagina == P::Pomodoro && motor.pomodoro.rodando)) {
            lcd.startWrite();
            lcd.setClipRect(0,42,240,50);
            lcd.fillRect(0,42,240,50,Tema::fundo);
            contagem(t);
            lcd.clearClipRect();
            lcd.endWrite();
        }
    }

    void desenharAviso() {
        const auto a = motor.aviso();
        const bool alarme = a >= Alarme1 && a <= Alarme3;
        cabecalho(alarme ? "Alarme" : a == FimTimer ? "Temporizador" : "Pomodoro");
        Menu::desenharIcone(alarme ? Icones::Alarme : a == FimTimer ? Icones::Timer : Icones::Pomodoro,
                            112,32,Tema::titulo);
        char texto[48];
        if (alarme) {
            const auto& v = motor.config.alarmes[a-Alarme1];
            snprintf(texto,sizeof texto,"Alarme %d   %02u:%02u",int(a),unsigned(v.hora),unsigned(v.minutos));
        } else if (a == FimTimer) strcpy(texto,"Tempo esgotado");
        else strcpy(texto,"Tempo de foco encerrado");
        escrever(texto,120,60,224,Tema::destaque,2);
        if (alarme) escrever("Enter: soneca de 5 min",120,94,224,Tema::texto);
        dica(alarme ? "Esc: desligar aviso" : "Enter / Esc: fechar aviso");
    }
}
