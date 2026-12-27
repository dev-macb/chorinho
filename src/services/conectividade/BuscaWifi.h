#pragma once
#include <core/conectividade/RedeWifi.h>

namespace BuscaWifi {
    enum class Estado { Buscando, Concluida, Falha };

    bool iniciar();
    Estado atualizar();
    void fechar();
    const std::vector<Wifi::Rede>& resultados();
}
