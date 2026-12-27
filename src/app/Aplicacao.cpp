#include "ui/Desempenho.h"
#include "Aplicacao.h"
#include "EventosGlobais.h"
#include "Telas.h"
#include "ui/telas/menu/Carrossel.h"
#include "ui/telas/gravador/Gravador.h"
#include "ui/telas/teclado/TecladoFisico.h"
#include "ui/telas/relogio/Relogio.h"
#include "ui/componentes/Lista.h"
#include "ui/telas/configuracoes/Configuracoes.h"
#include <core/interface/MenuPrincipal.h>
#include "services/audio/Reprodutor.h"
#include "services/conectividade/Infravermelho.h"
#include "services/sistema/Energia.h"
#include "services/sistema/Entrada.h"
#include <M5Cardputer.h>

namespace {
    using namespace Menu;
    Estado estado;
    Acao anterior = Acao::Nenhuma;

    Acao lerTeclado() {
        const auto teclas = Entrada::estado();
        if (teclas.apagar || Entrada::pressionada('`')) return Acao::Voltar;
        if (teclas.enter) return Acao::Confirmar;
        if (Entrada::pressionada(',')) return Acao::Esquerda;
        if (Entrada::pressionada('/')) return Acao::Direita;
        if (Entrada::pressionada(';')) return Acao::Cima;
        if (Entrada::pressionada('.')) return Acao::Baixo;
        if (Entrada::quantidade() == 1) {
            if (FerramentaRelogio::aberta()) {
                if (Entrada::pressionada('z')) return Acao::Zerar;
                if (Entrada::pressionada('r')) return Acao::ReiniciarCiclo;
                if (Entrada::pressionada('c')) return Acao::Configurar;
            }
            if (Entrada::pressionada('x')) return Acao::LimparTransferencia;
            if (Entrada::pressionada('a')) return Acao::Acoes;
            if (Entrada::pressionada('e')) return Acao::Editar;
            if (!estado.noSubmenu()) {
                for (int i = 0; i < 5; ++i)
                    if (Entrada::pressionada('1' + i)) return Acao(int(Acao::Numero1) + i);
            }
        }
        return Acao::Nenhuma;
    }

    bool tratarAcao(Acao acao) {
        if (acao == Acao::Nenhuma) return false;
        if (const auto* tela = Telas::ativa()) return tela->tratar && tela->tratar(estado, acao);
        if (estado.noSubmenu() && (acao == Acao::Cima || acao == Acao::Baixo)) {
            const auto antes = estado.linha();
            if (!estado.aplicar(acao)) return false;
            return Configuracoes::atualizarSelecao(estado, antes);
        }
        if (acao == Acao::Confirmar && Telas::abrir(estado)) return true;
        return estado.aplicar(acao);
    }

    void desenharConteudo() {
        UI_COMPLETA();
        pararRolagemLista();
        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        limparConteudo();
        if (const auto* ativa = Telas::ativa()) ativa->desenhar(estado);
        else if (estado.noSubmenu()) Configuracoes::desenhar(estado);
        else {
            UI_TELA("principal");
            desenharPrincipal(estado);
        }
        tela.endWrite();
    }

    // Recompõe a tela sem reiniciar a navegação nem os ajustes em edição.
    void restaurarTela() {
        UI_COMPLETA();
        Telas::retomar();
        EventosGlobais::prepararTela(!estado.noSubmenu());
        anterior = lerTeclado();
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
        case EventosGlobais::Resultado::SegundoPlano: Telas::atualizarSegundoPlano(); return;
        case EventosGlobais::Resultado::Menu: break;
    }
    const auto* tela = Telas::ativa();
    const auto modo = tela && tela->entrada ? tela->entrada() : Telas::Entrada::Acoes;
    const bool redesenhar = tela && tela->atualizar(true);
    if (redesenhar) desenharConteudo();
    if (modo == Telas::Entrada::Ocupada) {
        if (redesenhar) anterior = lerTeclado();
        return;
    }
    if (modo == Telas::Entrada::DiretaComRolagem) {
        anterior = lerTeclado();
        atualizarRolagemLista();
        return;
    }
    tela = Telas::ativa();
    if (modo == Telas::Entrada::Direta ||
        (tela && tela->entrada && tela->entrada() == Telas::Entrada::Direta)) {
        anterior = lerTeclado();
        if (tela && tela->tratarEntradaDireta && tela->tratarEntradaDireta()) desenharConteudo();
        return;
    }
    const Acao acao = lerTeclado();
    const bool estavaNoSubmenu = estado.noSubmenu();
    if (acao != anterior && tratarAcao(acao)) {
        if (tela && tela->restaurarAoSair && Telas::ativa() != tela) {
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
