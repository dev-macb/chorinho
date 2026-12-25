#pragma once
#include <string>
#include <vector>

namespace BuscaBle {
    enum class Estado { Buscando, Concluida, Falha };
    constexpr unsigned limite = 32;

    struct Dispositivo {
        std::string nome;
        std::string endereco;
        int rssi;

        bool temSinal() const { return rssi != 127; }
    };

    bool iniciar();
    Estado atualizar();
    void fechar();
    const std::vector<Dispositivo>& resultados();
}
