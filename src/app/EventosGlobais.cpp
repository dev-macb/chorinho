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
#include "ui/telas/bluetooth/EnumeracaoBle.h"
#include "ui/telas/infravermelho/Infravermelho.h"
#include "services/conectividade/Infravermelho.h"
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
        status.alimentacaoDetectada = bateria.alimentacaoDetectada();
        const bool relogio = Tempo::motor.temFuncaoAtiva(horaValida);
        if (disfarce.bloqueado()) {
            using Conectividade::Radio;
            sinais.relogio = relogio;
            sinais.wifi = Conectividade::ativo(Radio::Wifi);
            sinais.carregando = bateria.carga == Energia::Carga::Confirmada;
            sinais.indicioCarga = bateria.carga == Energia::Carga::Estimada;
            sinais.nivel = status.nivel;
            mostrarNotificacoes(forcar);
            return;
        }
        // No menu principal, o relógio é o único ícone de notificação.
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
        const auto aviso = Tempo::motor.aviso();
        using Conectividade::Radio;
        using Energia::Atividade;
        const auto registrar = [](Atividade atividade, bool ativa) -> uint8_t {
            return ativa ? static_cast<uint8_t>(atividade) : 0;
        };
        mudouCarga = Energia::atualizarCarga(
            registrar(Atividade::Audio, Reprodutor::tocando()) |
            registrar(Atividade::Microfone, Gravador::monitorando()) |
            registrar(Atividade::Cartao, Cartao::operando()) |
            registrar(Atividade::Wifi, Conectividade::ativo(Radio::Wifi)) |
            registrar(Atividade::Ble, Conectividade::ativo(Radio::Ble)) |
            registrar(Atividade::Infravermelho, (Infravermelho::emissor().estado == Infravermelho::Estado::Enviando)) |
            registrar(Atividade::Aviso, aviso != Tempo::Nenhum));
        if (aviso != Tempo::Nenhum) {
            EnumeracaoBle::ocultar();
            if (!Gravador::monitorando()) Tempo::tocarAviso();
        } else if (disfarce.bloqueado()) {
            EnumeracaoBle::atualizar(false);
        }
        const uint32_t agora = millis();
        const bool pressionouG0 = M5Cardputer.BtnA.wasPressed();
        using EventoTela = Energia::Inatividade::Evento;
        const auto eventoTela = Energia::atualizarTela(
            pressionouG0 || M5Cardputer.BtnA.isPressed(), aviso != Tempo::Nenhum);
        const bool entradaPermitida = eventoTela == EventoTela::Normal;
        if (aviso == Tempo::Nenhum && !entradaPermitida) {
            const bool acordou = eventoTela == EventoTela::Acordar;
            if (!disfarce.bloqueado()) return acordou ? Resultado::Restaurar : Resultado::SegundoPlano;
            if (acordou) desenharBloqueio(disfarce.instante());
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
                Bloqueio::atualizar(disfarce.instante());
                if (renovarStatus()) atualizarStatus();
                else mostrarNotificacoes();
                return Resultado::Consumido;
            case Evento::Sair:
                return Resultado::Restaurar;
            case Evento::Aguardar: return Resultado::Consumido;
            case Evento::Menu: return Resultado::Menu;
            case Evento::Aviso: {
                const auto acao = entradaPermitida ? lerTeclado() : Acao::Nenhuma;
                const auto resultado = tratarAviso(aviso, acao, anterior);
                anterior = acao;
                return resultado == Resultado::Consumido ? Resultado::SegundoPlano : resultado;
            }
        }
        return Resultado::Consumido;
    }
}
