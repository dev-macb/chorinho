#pragma once
#include "ui/Layout.h"
#include <core/interface/MenuPrincipal.h>
#include <core/sistema/Sistema.h>
#include <core/sistema/Ajuste.h>
#include <core/relogio/Relogio.h>
#include "services/conectividade/Conectividade.h"

namespace Menu {
    constexpr Conectividade::Radio radios[] = {
        Conectividade::Radio::Wifi, Conectividade::Radio::Ble
    };
    void desenharConfirmacao(const Sistema& sistema, bool parcial);
    void desenharSubmenu(const Estado& estado, const Sistema& sistema, bool emConectividade, size_t linhaRadio, Linhas linhas = {});
    void desenharBateria(bool completa = true);
    void desenharTela(PainelTela::Item linha, bool bloqueio, bool erro, bool erroPrevia, Linhas linhas = {});
    void desenharRelogio(const Relogio::Edicao& r, bool erro, int anterior = -1, bool mudouErro = false);
    void desenharSobre();
}
