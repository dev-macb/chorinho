#pragma once
#include <core/Sistema.h>
#include <core/Ajuste.h>
#include <core/Relogio.h>
#include <services/Conectividade.h>

namespace Menu {
    constexpr Conectividade::Radio radios[] = {
        Conectividade::Radio::Wifi, Conectividade::Radio::Ble
    };
    void desenharSubmenu(const Estado& estado, const Sistema& sistema, bool emConectividade, size_t linhaRadio);
    void desenharBateria();
    void desenharEnergia(bool erroAoSalvar);
    void desenharAjuste(const Ajuste* edicao, bool erroAoSalvar, bool erroPrevia);
    void desenharRelogio(const Relogio::Edicao& r, bool erro);
    void desenharSobre();
}
