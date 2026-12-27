#pragma once
#include <core/conectividade/RedeWifi.h>

namespace ConexaoWifi {
    using Estado = Wifi::Conexao::Estado;

    // Só começa com a conexão parada. A senha é ignorada em redes abertas e não fica guardada aqui.
    void conectar(const Wifi::Rede& rede, const char* senha);
    void desconectar();
    // Deve rodar em toda passagem do loop(), mesmo com a tela do Wi-Fi fechada.
    void atualizar();

    Estado estado();
    Wifi::Falha falha();
    bool conectadaA(const Wifi::Rede& rede);
    const std::string& nome();
    std::string ip();
    int sinal();
}
