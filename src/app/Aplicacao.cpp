#include "ui/Desempenho.h"
#include "Aplicacao.h"
#include "EventosGlobais.h"
#include "ui/telas/menu/Carrossel.h"
#include "ui/telas/explorador/Explorador.h"
#include "ui/telas/gravador/Gravador.h"
#include "ui/telas/teclado/TecladoFisico.h"
#include "ui/telas/diagnostico/Diagnostico.h"
#include "ui/telas/relogio/Relogio.h"
#include "ui/componentes/Lista.h"
#include "ui/telas/configuracoes/Configuracoes.h"
#include <core/interface/MenuPrincipal.h>
#include "ui/telas/bluetooth/EnumeracaoBle.h"
#include "ui/telas/infravermelho/Infravermelho.h"
#include "ui/telas/transferencias/Transferencias.h"
#include "services/audio/Reprodutor.h"
#include "services/conectividade/Infravermelho.h"
#include "services/sistema/Energia.h"
#include <M5Cardputer.h>

namespace {
    using namespace Menu;
    Estado estado;
    Acao anterior = Acao::Nenhuma;

    Acao lerTeclado() {
        auto& teclado = M5Cardputer.Keyboard;
        const auto& teclas = teclado.keysState();
        if (teclas.del || teclado.isKeyPressed('`')) return Acao::Voltar;
        if (teclas.enter) return Acao::Confirmar;
        if (teclado.isKeyPressed(',')) return Acao::Esquerda;
        if (teclado.isKeyPressed('/')) return Acao::Direita;
        if (teclado.isKeyPressed(';')) return Acao::Cima;
        if (teclado.isKeyPressed('.')) return Acao::Baixo;
        if (teclado.isPressed() == 1) {
            if (FerramentaRelogio::aberta()) {
                if (teclado.isKeyPressed('z')) return Acao::Zerar;
                if (teclado.isKeyPressed('r')) return Acao::ReiniciarCiclo;
                if (teclado.isKeyPressed('c')) return Acao::Configurar;
            }
            if (teclado.isKeyPressed('x')) return Acao::LimparTransferencia;
            if (teclado.isKeyPressed('a')) return Acao::Acoes;
            if (!estado.noSubmenu()) {
                for (int i = 0; i < 5; ++i)
                    if (teclado.isKeyPressed('1' + i)) return Acao(int(Acao::Numero1) + i);
            }
        }
        return Acao::Nenhuma;
    }

    bool tratarAcao(Acao acao) {
        if (acao == Acao::Nenhuma) return false;
        if (FerramentaRelogio::aberta()) return FerramentaRelogio::tratar(acao);
        if (Gravador::aberto()) return Gravador::tratar(acao);
        if (Diagnostico::aberto()) return Diagnostico::tratar(acao);
        if (EnumeracaoBle::aberta()) return EnumeracaoBle::tratar(acao);
        if (Transferencias::aberta()) return Transferencias::tratar(acao);
        if (Explorador::aberto()) return Explorador::tratar(acao);
        if (Configuracoes::aberta()) return Configuracoes::tratar(estado, acao);
        if (estado.noSubmenu() && (acao == Acao::Cima || acao == Acao::Baixo)) {
            const auto antes = estado.linha();
            if (!estado.aplicar(acao)) return false;
            return Configuracoes::atualizarSelecao(estado, antes);
        }
        if (acao != Acao::Confirmar) return estado.aplicar(acao);

        if (estado.relogioSelecionado()) FerramentaRelogio::abrir();
        else if (estado.gravadorSelecionado()) Gravador::abrir();
        else if (estado.diagnosticoSelecionado()) Diagnostico::abrir();
        else if (estado.reprodutorSelecionado()) Explorador::abrirAudio();
        else if (estado.transferenciasSelecionada()) Transferencias::abrir();
        else if (estado.tecladoUsbSelecionado()) TecladoFisico::abrir(TecladoHid::Modo::Usb);
        else if (estado.enumeracaoBleSelecionada()) EnumeracaoBle::abrir();
        else if (estado.tecladoBluetoothSelecionado()) TecladoFisico::abrir(TecladoHid::Modo::Bluetooth);
        else if (estado.infravermelhoSelecionado()) ControleIR::abrir();
        else if (estado.badUsbSelecionado() || estado.badBleSelecionado()) Explorador::abrirScripts(estado.badBleSelecionado());
        else if (estado.internoSelecionado()) Explorador::abrirInterno();
        else if (estado.cartaoSelecionado()) Explorador::abrir();
        else if (!Configuracoes::abrir(estado)) return estado.aplicar(acao);
        return true;
    }

    void desenharConteudo() {
        UI_COMPLETA();
        pararRolagemLista();
        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        limparConteudo();
        if (FerramentaRelogio::aberta()) FerramentaRelogio::desenhar();
        else if (TecladoFisico::aberto()) TecladoFisico::desenhar();
        else if (Transferencias::aberta()) Transferencias::desenhar();
        else if (EnumeracaoBle::aberta()) EnumeracaoBle::desenhar();
        else if (Gravador::aberto()) Gravador::desenhar();
        else if (ControleIR::aberto()) ControleIR::desenhar();
        else if (Diagnostico::aberto()) Diagnostico::desenhar();
        else if (Explorador::aberto()) Explorador::desenhar();
        else if (estado.noSubmenu()) Configuracoes::desenhar(estado);
        else {
            UI_TELA("principal");
            desenharPrincipal(estado);
        }
        tela.endWrite();
    }

    bool atualizarFerramentas(bool visivel) {
        bool mudou = EnumeracaoBle::atualizar(visivel);
        mudou |= Gravador::atualizar(visivel);
        mudou |= Diagnostico::verificar(visivel);
        mudou |= Explorador::verificar(visivel);
        mudou |= Transferencias::atualizar();
        return mudou;
    }

    void atualizarSegundoPlano() {
        if (ControleIR::aberto()) Infravermelho::atualizar();
        atualizarFerramentas(false);
        TecladoFisico::atualizar(false);
        if (Configuracoes::ocupada()) Configuracoes::concluirTransferencia();
    }

    // Recompõe a tela sem reiniciar a navegação nem os ajustes em edição.
    void restaurarTela() {
        UI_COMPLETA();
        TecladoFisico::retomar();
        EventosGlobais::prepararTela(!estado.noSubmenu());
        anterior = lerTeclado();
        if (ControleIR::aberto()) ControleIR::sincronizarTeclas();
        desenharConteudo();
    }
}

bool Aplicacao::ociosoComTelaApagada() {
    return Energia::tempo.telaApagada() && !TecladoFisico::aberto() && !Gravador::monitorando() &&
           !Reprodutor::tocando() && !(Infravermelho::emissor().estado == Infravermelho::Estado::Enviando);
}

void Aplicacao::iniciar() {
    if (EventosGlobais::iniciar() == EventosGlobais::Resultado::Restaurar) restaurarTela();
}

void Aplicacao::atualizar() {
    switch (EventosGlobais::atualizar(anterior, lerTeclado)) {
        case EventosGlobais::Resultado::Restaurar: restaurarTela(); return;
        case EventosGlobais::Resultado::Consumido: return;
        case EventosGlobais::Resultado::SegundoPlano: atualizarSegundoPlano(); return;
        case EventosGlobais::Resultado::Menu: break;
    }
    if (Configuracoes::ocupada()) {
        if (Configuracoes::concluirTransferencia()) {
            anterior = lerTeclado();
            desenharConteudo();
        }
        return;
    }
    if (ControleIR::aberto()) {
        if (ControleIR::atualizar()) desenharConteudo();
        anterior = lerTeclado();
        atualizarRolagemLista();
        return;
    }
    FerramentaRelogio::atualizar();
    if (atualizarFerramentas(true)) desenharConteudo();
    if (TecladoFisico::aberto()) {
        anterior = lerTeclado();
        if (TecladoFisico::atualizar()) desenharConteudo();
        return;
    }
    if (Explorador::editando()) {
        anterior = lerTeclado();
        if (Explorador::editar()) desenharConteudo();
        return;
    }
    const Acao acao = lerTeclado();
    const bool estavaNoSubmenu = estado.noSubmenu();
    const bool estavaNoRelogio = FerramentaRelogio::aberta();
    if (acao != anterior && tratarAcao(acao)) {
        if (estavaNoRelogio && !FerramentaRelogio::aberta()) {
            restaurarTela();
            return;
        }
        if (estavaNoSubmenu && !estado.noSubmenu()) {
            UI_COMPLETA();
            EventosGlobais::restaurarStatus();
            desenharConteudo();
        } else if (!estado.noSubmenu()) navegarPrincipal(estado);
        else desenharConteudo();
    }
    anterior = acao;
    atualizarRolagemLista();
    if (!estado.noSubmenu()) animarPrincipal();
    EventosGlobais::atualizarCabecalho(!estado.noSubmenu());
}
