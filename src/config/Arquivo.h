#pragma once

namespace Config {
    enum class Resultado { Pendente, Salvo, Importado, SemCartao, Ausente, Invalido,
                           FalhaSD, FalhaNVS, Recuperar, SemMemoria };
    void transferir(bool importar);
    Resultado resultado();
    const char* mensagem(Resultado resultado);
}
