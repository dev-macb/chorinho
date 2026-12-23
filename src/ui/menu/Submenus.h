#pragma once
#include "ui/Layout.h"
#include <core/Sistema.h>
#include <core/Ajuste.h>
#include <core/Relogio.h>
#include <services/Conectividade.h>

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
