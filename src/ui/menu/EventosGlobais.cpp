#include "ui/Desempenho.h"
#include "EventosGlobais.h"
#include "Configuracoes.h"
#include "Explorador.h"
#include "Gravador.h"
#include "Infravermelho.h"
#include "Relogio.h"
#include "TecladoFisico.h"
#include "config/Preferencias.h"
#include "services/Energia.h"
#include "services/Relogio.h"
#include "services/Reprodutor.h"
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

    static void atualizarStatus(bool forcar = false) {
        tm horario = {};
        const bool horaValida = Relogio::ler(horario);
        const auto bateria = Energia::lerBateria();
        desenharStatus({horaValida ? horario.tm_hour * 60 + horario.tm_min : -1,
                        bateria.valida() ? bateria.nivel : -1,
                        Energia::indicadorVerde(), Tempo::motor.temFuncaoAtiva(horaValida)}, forcar);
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
            ControleIR::suspender();
            Tempo::tocarAviso();
        }
        using Bloqueio::Evento;
        const auto evento = disfarce.atualizar(millis(), M5Cardputer.BtnA.wasPressed(),
                                               M5Cardputer.Keyboard.isPressed() != 0, aviso != Tempo::Nenhum);
        switch (evento) {
            case Evento::Entrar:
                TecladoFisico::fechar();
                Gravador::interromper();
                ControleIR::suspender();
                Explorador::pararSimulacao();
                Reprodutor::pausar();
                avisoVisivel = Tempo::Nenhum;
                Energia::permitirEntrada(true);
                desenharBloqueio();
                return Resultado::Consumido;
            case Evento::Animar:
                if (renovarStatus()) atualizarStatus();
                Bloqueio::atualizar(disfarce.instante());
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
