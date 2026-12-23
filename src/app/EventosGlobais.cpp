#include "ui/Desempenho.h"
#include "EventosGlobais.h"
#include "ui/telas/configuracoes/Configuracoes.h"
#include "ui/telas/explorador/Explorador.h"
#include "ui/telas/gravador/Gravador.h"
#include "ui/telas/relogio/Relogio.h"
#include "ui/telas/teclado/TecladoFisico.h"
#include "config/Preferencias.h"
#include "services/armazenamento/Cartao.h"
#include "services/conectividade/Conectividade.h"
#include "services/sistema/Energia.h"
#include "services/sistema/Relogio.h"
#include "services/audio/Reprodutor.h"
#include "services/armazenamento/TarefaSD.h"
#include "services/sistema/Tempo.h"
#include "ui/telas/bloqueio/Bloqueio.h"
#include "ui/componentes/BarraStatus.h"
#include "ui/componentes/Texto.h"
#include <core/bloqueio/Disfarce.h>

namespace EventosGlobais {
    using namespace Menu;
    static Bloqueio::Controle disfarce;
    static uint32_t ultimaConsulta;
    static Tempo::Aviso avisoVisivel = Tempo::Nenhum;
    static uint32_t inicioAviso;
    static bool mudouCarga;
    static Status status;
    static Bloqueio::Sinais sinais;

    // O SD é consultado a cada quadro. Os demais sinais acompanham o relógio e a bateria.
    static void mostrarNotificacoes(bool forcar = false) {
        sinais.sd = Cartao::montado();
        sinais.operando = Cartao::operando();
        Bloqueio::notificar(sinais);
        const auto cena = Bloqueio::cena();
        status.bateriaBaixa = Bloqueio::bateriaBaixa();
        status.icones = Bloqueio::icones();
        status.emCena = unsigned(cena) < Bloqueio::totalIcones ? int(cena) : -1;
        desenharStatus(status, forcar);
    }

    static void atualizarStatus(bool forcar = false) {
        tm horario = {};
        const bool horaValida = Relogio::ler(horario);
        const auto bateria = Energia::lerBateria();
        status.minutoDoDia = horaValida ? horario.tm_hour * 60 + horario.tm_min : -1;
        status.nivel = bateria.valida() ? bateria.nivel : -1;
        status.carregando = Energia::indicadorVerde();
        const bool relogio = Tempo::motor.temFuncaoAtiva(horaValida);
        if (disfarce.bloqueado()) {
            using Conectividade::Radio;
            sinais.relogio = relogio;
            sinais.bluetooth = Conectividade::ativo(Radio::Ble);
            sinais.wifi = Conectividade::ativo(Radio::Wifi);
            sinais.carregando = status.carregando;
            sinais.nivel = status.nivel;
            mostrarNotificacoes(forcar);
            return;
        }
        // O menu principal mostra somente o relógio.
        status.bateriaBaixa = false;
        status.icones = relogio ? 1u << unsigned(Bloqueio::Item::Relogio) : 0;
        status.emCena = -1;
        desenharStatus(status, forcar);
    }

    static bool renovarStatus() {
        const uint32_t agora = millis();
        if (!mudouCarga && agora - ultimaConsulta < 5000) return false;
        ultimaConsulta = agora;
        return true;
    }

    void prepararTela(bool mostrarStatus) {
        auto& tela = M5Cardputer.Display;
        tela.fillScreen(Tema::fundo);
        tela.drawFastHLine(Layout::margem, alturaCabecalho, Layout::util, Tema::secundario);
        if (mostrarStatus) atualizarStatus(true);
        ultimaConsulta = millis();
    }

    void restaurarStatus() {
        limparCabecalho();
        atualizarStatus(true);
        ultimaConsulta = millis();
    }

    void atualizarCabecalho(bool principal) {
        const bool bateria = Configuracoes::exibindoBateria();
        if (FerramentaRelogio::aberta() || (!principal && !bateria) || !renovarStatus()) return;
        if (bateria) Configuracoes::atualizarBateria();
        else atualizarStatus();
    }

    bool permitirEntrada() {
        const bool atividade = TecladoFisico::aberto() || Gravador::monitorando() ||
                               Explorador::simulando() || Reprodutor::tocando();
        return Energia::permitirEntrada(atividade);
    }

    static void desenharBloqueio(uint32_t tempo = 0) {
        UI_COMPLETA();
        UI_TELA("bloqueio");
        // Depois de um aviso, a cena continua de onde parou.
        if (!tempo) Bloqueio::reiniciar();
        prepararTela(true);
        Bloqueio::iniciar(tempo);
    }

    Resultado iniciar() {
        Energia::iniciar();
        Tempo::iniciar();
        disfarce.iniciar(millis(), Config::atual().iniciarBloqueado);
        if (disfarce.bloqueado()) {
            desenharBloqueio();
            return Resultado::Consumido;
        }
        return Resultado::Restaurar;
    }

    static Resultado tratarAviso(Tempo::Aviso aviso, Acao acao, Acao anterior) {
        if (avisoVisivel != aviso) {
            Explorador::pararSimulacao();
            Reprodutor::pausar();
            avisoVisivel = aviso;
            inicioAviso = millis();
            UI_COMPLETA();
            UI_TELA("aviso");
            prepararTela(false);
            FerramentaRelogio::desenharAviso();
        } else if ((acao != anterior && (acao == Acao::Confirmar || acao == Acao::Voltar)) ||
                   (aviso == Tempo::FimFoco && millis() - inicioAviso >= 5000)) {
            Tempo::dispensar(acao == Acao::Confirmar);
            avisoVisivel = Tempo::Nenhum;
            if (Tempo::motor.aviso() == Tempo::Nenhum) {
                if (disfarce.bloqueado()) {
                    desenharBloqueio(disfarce.instante());
                } else return Resultado::Restaurar;
            }
        }
        return Resultado::Consumido;
    }

    Resultado atualizar(Acao& anterior, Acao (*lerTeclado)()) {
        Tempo::atualizar();
        const bool anteriorCarga = Energia::indicadorVerde();
        Energia::atualizarCarga();
        mudouCarga = anteriorCarga != Energia::indicadorVerde();
        const auto aviso = Tempo::motor.aviso();
        if (aviso != Tempo::Nenhum) {
            TecladoFisico::fechar();
            Gravador::interromper();
            Tempo::tocarAviso();
        }
        using Bloqueio::Evento;
        const auto evento = disfarce.atualizar(millis(), M5Cardputer.BtnA.wasPressed(),
                                               M5Cardputer.Keyboard.isPressed() != 0, aviso != Tempo::Nenhum);
        switch (evento) {
            case Evento::Entrar:
                TecladoFisico::fechar();
                Gravador::interromper();
                Explorador::pararSimulacao();
                Reprodutor::pausar();
                avisoVisivel = Tempo::Nenhum;
                Energia::permitirEntrada(true);
                desenharBloqueio();
                return Resultado::Consumido;
            case Evento::Animar:
                if (renovarStatus()) atualizarStatus();
                Bloqueio::atualizar(disfarce.instante());
                mostrarNotificacoes();
                return Resultado::Consumido;
            case Evento::Sair:
                Energia::permitirEntrada(true);
                return Resultado::Restaurar;
            case Evento::Aguardar: return Resultado::Consumido;
            case Evento::Menu: return Resultado::Menu;
            case Evento::Aviso: {
                Energia::permitirEntrada(true);
                const auto acao = lerTeclado();
                const auto resultado = tratarAviso(aviso, acao, anterior);
                anterior = acao;
                return resultado;
            }
        }
        return Resultado::Consumido;
    }
}
