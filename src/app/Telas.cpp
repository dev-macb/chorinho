#include "Telas.h"
#include "services/audio/Reprodutor.h"
#include "services/conectividade/Infravermelho.h"
#ifdef CHORINHO_TESTE_LUA
#include "ui/telas/apps/TesteLua.h"
#else
#include "ui/telas/apps/Gerenciar.h"
#include "ui/telas/apps/Instalados.h"
#endif
#include "ui/telas/bluetooth/EnumeracaoBle.h"
#include "ui/telas/configuracoes/Configuracoes.h"
#include "ui/telas/diagnostico/Diagnostico.h"
#include "ui/telas/explorador/Explorador.h"
#include "ui/telas/gravador/Gravador.h"
#include "ui/telas/infravermelho/Infravermelho.h"
#include "ui/telas/relogio/Relogio.h"
#include "ui/telas/teclado/TecladoFisico.h"
#include "ui/telas/transferencias/Transferencias.h"
#include "ui/telas/wifi/RedesWifi.h"

namespace Telas {
    using namespace Menu;

    template<Destino destino, void (*funcao)()>
    static bool abrirDestino(const Estado& menu) {
        if (menu.destino() != destino) return false;
        funcao();
        return true;
    }

    template<bool (*funcao)(Acao)>
    static bool tratarAcao(const Estado&, Acao acao) { return funcao(acao); }

    template<void (*funcao)()>
    static void desenhar(const Estado&) { funcao(); }

    static bool abrirTeclado(const Estado& menu) {
        switch (menu.destino()) {
            case Destino::TecladoUsb: TecladoFisico::abrir(TecladoHid::Modo::Usb); return true;
            case Destino::TecladoBluetooth: TecladoFisico::abrir(TecladoHid::Modo::Bluetooth); return true;
            default: return false;
        }
    }

    static bool abrirExplorador(const Estado& menu) {
        switch (menu.destino()) {
            case Destino::CartaoSD: Explorador::abrir(); return true;
            case Destino::Interno: Explorador::abrirInterno(); return true;
            case Destino::Reprodutor: Explorador::abrirAudio(); return true;
            case Destino::BadUsb: Explorador::abrirScripts(false); return true;
            case Destino::BadBle: Explorador::abrirScripts(true); return true;
            default: return false;
        }
    }

    // O Explorador fica acima de Configurações durante a formatação iniciada por lá.
    static const Tela registro[] = {
#ifdef CHORINHO_TESTE_LUA
        {abrirDestino<Destino::Instalados, TesteLua::abrir>, TesteLua::aberto, tratarAcao<TesteLua::tratar>,
         TesteLua::atualizar, desenhar<TesteLua::desenhar>},
#else
        {abrirDestino<Destino::Instalados, AppsInstalados::abrir>, AppsInstalados::aberta,
         tratarAcao<AppsInstalados::tratar>, AppsInstalados::atualizar, desenhar<AppsInstalados::desenhar>,
         [] { return AppsInstalados::executando() ? Entrada::DiretaComRolagem : Entrada::Acoes; },
         [](Interrupcao) { AppsInstalados::suspender(); }, AppsInstalados::retomar},
        {abrirDestino<Destino::Gerenciar, AppsGerenciar::abrir>, AppsGerenciar::aberta,
         tratarAcao<AppsGerenciar::tratar>, AppsGerenciar::atualizar, desenhar<AppsGerenciar::desenhar>},
#endif
        {abrirDestino<Destino::Relogio, FerramentaRelogio::abrir>, FerramentaRelogio::aberta,
         tratarAcao<FerramentaRelogio::tratar>, [](bool visivel) {
             if (visivel) FerramentaRelogio::atualizar();
             return false;
         }, desenhar<FerramentaRelogio::desenhar>, nullptr, nullptr, nullptr, true},
        {abrirTeclado, TecladoFisico::aberto, nullptr, TecladoFisico::atualizar,
         desenhar<TecladoFisico::desenhar>, [] { return Entrada::Direta; },
         [](Interrupcao motivo) { if (motivo == Interrupcao::Bloqueio) TecladoFisico::suspender(); },
         TecladoFisico::retomar},
        {abrirDestino<Destino::Transferencias, Transferencias::abrir>, Transferencias::aberta,
         tratarAcao<Transferencias::tratar>, [](bool) { return Transferencias::atualizar(); },
         desenhar<Transferencias::desenhar>},
        {abrirDestino<Destino::EnumeracaoBle, EnumeracaoBle::abrir>, EnumeracaoBle::aberta,
         tratarAcao<EnumeracaoBle::tratar>, EnumeracaoBle::atualizar, desenhar<EnumeracaoBle::desenhar>,
         nullptr, [](Interrupcao motivo) { if (motivo != Interrupcao::TelaApagada) EnumeracaoBle::ocultar(); }},
        {abrirDestino<Destino::Wifi, RedesWifi::abrir>, RedesWifi::aberta,
         tratarAcao<RedesWifi::tratar>, RedesWifi::atualizar, desenhar<RedesWifi::desenhar>,
         [] { return RedesWifi::digitando() ? Entrada::Direta : Entrada::Acoes; },
         [](Interrupcao motivo) {
             if (motivo != Interrupcao::TelaApagada) RedesWifi::ocultar();
             if (motivo == Interrupcao::Bloqueio) RedesWifi::suspender();
         }, RedesWifi::retomar, false, RedesWifi::editar},
        {abrirDestino<Destino::Gravador, Gravador::abrir>, Gravador::aberto,
         tratarAcao<Gravador::tratar>, Gravador::atualizar, desenhar<Gravador::desenhar>,
         nullptr, [](Interrupcao motivo) { if (motivo == Interrupcao::Bloqueio) Gravador::interromper(); }},
        {abrirDestino<Destino::Infravermelho, ControleIR::abrir>, ControleIR::aberto,
         nullptr, [](bool visivel) {
             if (visivel) return ControleIR::atualizar();
             Infravermelho::atualizar();
             return false;
         }, desenhar<ControleIR::desenhar>, [] { return Entrada::DiretaComRolagem; },
         [](Interrupcao motivo) { if (motivo == Interrupcao::Bloqueio) ControleIR::suspender(); },
         ControleIR::sincronizarTeclas},
        {abrirDestino<Destino::Diagnostico, Diagnostico::abrir>, Diagnostico::aberto,
         tratarAcao<Diagnostico::tratar>, Diagnostico::verificar, desenhar<Diagnostico::desenhar>},
        {abrirExplorador, Explorador::aberto, tratarAcao<Explorador::tratar>, Explorador::verificar,
         desenhar<Explorador::desenhar>, [] { return Explorador::editando() ? Entrada::Direta : Entrada::Acoes; },
         [](Interrupcao motivo) {
             if (motivo != Interrupcao::Bloqueio) return;
             Explorador::pararSimulacao();
             Reprodutor::pausar();
         }, nullptr, false, Explorador::editar},
        {Configuracoes::abrir, Configuracoes::aberta, Configuracoes::tratar,
         [](bool) { return Configuracoes::ocupada() && Configuracoes::concluirTransferencia(); },
         Configuracoes::desenhar,
         [] { return Configuracoes::ocupada() ? Entrada::Ocupada : Entrada::Acoes; }}
    };

    bool abrir(const Estado& menu) {
        for (const auto& tela : registro)
            if (tela.abrir(menu)) return true;
        return false;
    }

    const Tela* ativa() {
        for (const auto& tela : registro)
            if (tela.aberta()) return &tela;
        return nullptr;
    }

    void atualizarSegundoPlano() {
        for (const auto& tela : registro)
            if (tela.aberta()) tela.atualizar(false);
    }

    void atualizarBloqueio() {
        EnumeracaoBle::atualizar(false);
        RedesWifi::atualizar(false);
#ifndef CHORINHO_TESTE_LUA
        if (AppsInstalados::aberta()) AppsInstalados::atualizar(false);
        if (AppsGerenciar::aberta()) AppsGerenciar::atualizar(false);
#endif
    }

    void interromper(Interrupcao motivo) {
        for (const auto& tela : registro)
            if (tela.interromper && tela.aberta()) tela.interromper(motivo);
    }

    void retomar() {
        for (const auto& tela : registro)
            if (tela.retomar && tela.aberta()) tela.retomar();
    }
}
