#pragma once

#include <stddef.h>

// Nos submenus, a linha 0 é Voltar. O foco inicial fica na opção seguinte.
constexpr size_t primeiraOpcao = 1;

// Cada nível guarda o índice selecionado no respectivo menu.
template <size_t Capacidade>
class Navegacao {
    static_assert(Capacidade > 0, "Reserve pelo menos um nível para o menu inicial");
    size_t selecoes[Capacidade] = {};
    size_t nivel = 0;

public:
    size_t nivelAtual() const { return nivel; }
    bool naRaiz() const { return nivel == 0; }
    size_t selecaoRaiz() const { return selecoes[0]; }
    size_t selecaoPai() const { return selecoes[nivel ? nivel - 1 : 0]; }
    size_t selecionado() const { return selecoes[nivel]; }
    void selecionar(size_t indice) { selecoes[nivel] = indice; }

    bool entrar(size_t inicial = 0) {
        if (nivel + 1 >= Capacidade) {
            return false;
        }

        ++nivel;
        selecionar(inicial);
        return true;
    }

    bool voltar() {
        if (nivel == 0) {
            return false;
        }

        --nivel;
        return true;
    }
};
