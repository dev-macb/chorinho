#include "ui/Desempenho.h"
#include "EventosGlobais.h"
#include "Configuracoes.h"
#include "EnumeracaoBle.h"
#include "Explorador.h"
#include "Gravador.h"
#include "Infravermelho.h"
#include "Relogio.h"
#include "TecladoFisico.h"
#include "config/Preferencias.h"
#include "services/Cartao.h"
#include "services/Conectividade.h"
#include "services/Energia.h"
#include "services/Relogio.h"
#include "services/Reprodutor.h"
#include "services/TarefaSD.h"
#include "services/Tempo.h"
#include "ui/bloqueio/Bloqueio.h"
#include "ui/componentes/BarraStatus.h"
#include "ui/componentes/Texto.h"
#include <core/Disfarce.h>

namespace EventosGlobais {
    using namespace Menu;
    static Bloqueio::Controle disfarce;
    static uint32_t ultimaConsulta;
    static Tempo::Aviso avisoVisivel = Tempo::Nenhum;
    static uint32_t inicioAviso;
    static bool mudouCarga;
    static Status status;
    static Bloqueio::Sinais sinais;

    // O SD e o BLE mudam entre as atualizações periódicas do cabeçalho.
    static void mostrarNotificacoes(bool forcar = false) {
        sinais.sd = Cartao::montado();
        sinais.operando = Cartao::operando();
        sinais.bluetooth = Conectividade::ativo(Conectividade::Radio::Ble);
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
        return Energia::permitirEntrada(atividade || M5Cardputer.BtnA.isPressed());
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
            TecladoFisico::suspender();
            EnumeracaoBle::ocultar();
            Gravador::interromper();
            ControleIR::suspender();
            Tempo::tocarAviso();
        }
        if (disfarce.bloqueado() || aviso != Tempo::Nenhum) EnumeracaoBle::atualizar(false);
        const uint32_t agora = millis();
        const bool pressionouG0 = M5Cardputer.BtnA.wasPressed();
        if (aviso == Tempo::Nenhum && (disfarce.bloqueado() || pressionouG0) &&
            !Energia::permitirEntrada(pressionouG0 || M5Cardputer.BtnA.isPressed())) {
            disfarce.pausar(agora);
            return Resultado::Consumido;
        }
        using Bloqueio::Evento;
        const auto evento = disfarce.atualizar(agora, pressionouG0,
                                               M5Cardputer.Keyboard.isPressed() != 0, aviso != Tempo::Nenhum);
        switch (evento) {
            case Evento::Entrar:
                TecladoFisico::suspender();
                EnumeracaoBle::ocultar();
                Gravador::interromper();
                ControleIR::suspender();
                Explorador::pararSimulacao();
                Reprodutor::pausar();
                avisoVisivel = Tempo::Nenhum;
                desenharBloqueio();
                return Resultado::Consumido;
            case Evento::Animar:
                if (renovarStatus()) atualizarStatus();
                Bloqueio::atualizar(disfarce.instante());
                mostrarNotificacoes();
                return Resultado::Consumido;
            case Evento::Sair:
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
