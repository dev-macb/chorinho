#pragma once
#include <stdint.h>

struct Espaco {
    uint64_t total;
    uint64_t usado;

    bool valido() const { return total > 0 && usado <= total; }
    uint64_t livre() const { return valido() ? total - usado : 0; }
    unsigned percentual() const {
        return valido() ? (usado * 100 + total / 2) / total : 0;
    }
    unsigned barra() const { return valido() ? usado * 200 / total : 0; }
};
