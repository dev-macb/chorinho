#pragma once
#include <cstring>

template<size_t Capacidade>
class EntradaTexto {
    char valor[Capacidade + 1] = {};
    size_t pos = 0;
public:
    const char* texto() const { return valor; }
    size_t cursor() const { return pos; }
    bool iniciar(const char* inicial = "") {
        const auto tamanho = strlen(inicial);
        if (tamanho > Capacidade) return false;
        memcpy(valor, inicial, tamanho + 1);
        pos = tamanho;
        return true;
    }
    // Apaga todos os bytes, inclusive os que sobraram depois do fim do texto.
    void limpar() {
        memset(valor, 0, sizeof valor);
        pos = 0;
    }
    void inicio() { pos = 0; }
    void fim() { pos = strlen(valor); }
    void esquerda() {
        if (!pos) return;
        do { --pos; } while (pos && (valor[pos] & 0xc0) == 0x80);
    }
    void direita() {
        if (!valor[pos]) return;
        do { ++pos; } while ((valor[pos] & 0xc0) == 0x80);
    }
    void apagar() {
        if (!pos) return;
        const size_t antes = pos;
        esquerda();
        memmove(valor + pos, valor + antes, strlen(valor + antes) + 1);
    }
    bool inserir(char c) {
        if (c < 32 || c > 126 || strlen(valor) >= Capacidade) return false;
        memmove(valor + pos + 1, valor + pos, strlen(valor + pos) + 1);
        valor[pos++] = c;
        return true;
    }
};
