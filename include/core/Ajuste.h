#pragma once

class Ajuste {
    const int minimo;
    const int padrao;
    int salvo;
    int valor = salvo;

public:
    Ajuste(int limite, int inicial) : minimo(limite), padrao(inicial), salvo(inicial) {}
    void carregar(int percentual) {
        salvo = percentual >= minimo && percentual <= 100 && percentual % 5 == 0
            ? percentual : padrao;
        cancelar();
    }
    int percentual() const { return valor; }
    int intensidade() const { return (valor * 255 + 50) / 100; }
    bool alterado() const { return valor != salvo; }
    void ajustar(bool aumentar) {
        if (aumentar && valor < 100) valor += 5;
        if (!aumentar && valor > minimo) valor -= 5;
    }
    void confirmar() { salvo = valor; }
    void cancelar() { valor = salvo; }
};
