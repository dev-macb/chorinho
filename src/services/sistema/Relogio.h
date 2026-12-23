#pragma once
#include <core/relogio/Relogio.h>
#include <sys/time.h>

namespace Relogio {
    inline bool ler(tm& local) {
        const time_t agora = time(nullptr);
        return localtime_r(&agora, &local) && valida(local);
    }

    inline Edicao abrir() {
        tm local = {};
        if (!ler(local)) {
            // Usa a data da compilação apenas como ponto de partida do editor.
            local = {};
            strptime(__DATE__, "%b %d %Y", &local);
        }
        return Edicao(local);
    }

    inline bool salvar(const Edicao& edicao) {
        const timeval valor = {edicao.instante(), 0};
        if (valor.tv_sec < 0 || settimeofday(&valor, nullptr) != 0) return false;
        const auto lido = time(nullptr);
        return lido >= valor.tv_sec && lido - valor.tv_sec <= 1;
    }
}
