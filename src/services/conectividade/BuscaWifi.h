#pragma once
#include <core/conectividade/RedeWifi.h>

namespace BuscaWifi {
    using Estado = Wifi::EstadoBusca;

    bool iniciar();
    Estado atualizar();
    void fechar();
    const std::vector<Wifi::Rede>& resultados();
}
