#pragma once
#include <core/energia/Inatividade.h>
#include <string>

namespace Config {
    constexpr size_t limite = 2048;
    constexpr int brilhoInicial = 80;
    constexpr int volumeInicial = 30;
    constexpr int leituraInicial = 1000;
    constexpr int tomInicial = 660;
    constexpr int passoInicial = 35;

    struct Perfil {
        int brilho = brilhoInicial;
        bool iniciarBloqueado = false;
        int volume = volumeInicial;
        int inatividade = 0;
        bool wifi = false;
        bool ble = false;
        int leituraMs = leituraInicial;
        int tomHz = tomInicial;
        int passoMs = passoInicial;
        std::string extras = "{}";
    };

    inline bool valido(const Perfil& p) {
        if (p.brilho < 5 || p.brilho > 100 || p.brilho % 5 ||
            p.volume < 0 || p.volume > 100 || p.volume % 5 ||
            p.leituraMs < 0 || p.leituraMs > 5000 ||
            p.tomHz < 100 || p.tomHz > 2000 ||
            p.passoMs < 10 || p.passoMs > 200) return false;
        for (auto tempo : Energia::tempos)
            if (p.inatividade == tempo.segundos) return true;
        return false;
    }
}
