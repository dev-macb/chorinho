#pragma once
#include <core/conectividade/RedeWifi.h>

// Uma única rede, gravada na NVS sem cifra e fora do perfil exportável.
namespace RedeSalva {
    void carregar();
    // Vazio quando não há rede lembrada. A senha não fica na memória.
    const std::string& nome();
    bool lembrada(const Wifi::Rede& rede);
    bool ler(Wifi::RedeLembrada& destino);
    bool salvar(const Wifi::Rede& rede, const char* senha);
    bool esquecer();
}
