#pragma once
#include <array>
#include <cstdint>
#include <cstddef>

namespace TecladoHid {
    enum class Modo { Usb, Bluetooth };
    enum class Estado { Fechado, Falha, Desconectado, AguardandoSoltar, Ativo };
    using Relatorio = std::array<uint8_t, 8>;

    class CodigoPareamento {
        uint32_t numero = 0;
        unsigned digitos = 0;

    public:
        static constexpr unsigned tamanho = 6;
        unsigned quantidade() const { return digitos; }
        bool completo() const { return digitos == tamanho; }
        uint32_t valor() const { return numero; }

        bool digitar(char tecla) {
            if (tecla < '0' || tecla > '9' || completo()) return false;
            numero = numero * 10 + (tecla - '0');
            ++digitos;
            return true;
        }

        bool apagar() {
            if (!digitos) return false;
            numero /= 10;
            --digitos;
            return true;
        }
    };

    // Usos da página Keyboard/Keypad do padrão HID.
    inline uint8_t funcao(uint8_t tecla) {
        switch (tecla) {
            case 0x36: return 0x50; // vírgula: esquerda
            case 0x38: return 0x4f; // barra: direita
            case 0x33: return 0x52; // ponto e vírgula: cima
            case 0x37: return 0x51; // ponto: baixo
            case 0x35: return 0x29; // crase: Esc
            default: return tecla;
        }
    }

    struct Sessao {
        Modo modo = Modo::Usb;
        Estado estado = Estado::Fechado;
        Relatorio anterior{};
        uint8_t atalhos = 0;

        void abrir(Modo escolha, bool ok) {
            modo = escolha;
            estado = ok ? Estado::Desconectado : Estado::Falha;
            anterior = {};
            atalhos = 0;
        }

        bool conectar(bool presente) {
            if (estado == Estado::Fechado || estado == Estado::Falha) return false;
            const bool conectado = estado != Estado::Desconectado;
            if (presente == conectado) return false;
            estado = presente ? Estado::AguardandoSoltar : Estado::Desconectado;
            anterior = {};
            atalhos = 0;
            return true;
        }

        template<class Enviar>
        bool ativar(bool teclaPressionada, Enviar enviar) {
            if (estado != Estado::AguardandoSoltar || teclaPressionada || !enviar(Relatorio{}))
                return false;
            estado = Estado::Ativo;
            return true;
        }

        template<class Enviar>
        bool suspender(Enviar enviar) {
            if (estado != Estado::Ativo) return true;
            if (anterior != Relatorio{} && !enviar(Relatorio{})) return false;
            estado = Estado::AguardandoSoltar;
            anterior = {};
            atalhos = 0;
            return true;
        }

        // O significado de uma seta permanece até soltar a tecla física.
        Relatorio ler(uint8_t modificadores, bool fn, const uint8_t* teclas, size_t n) {
            Relatorio atual{};
            atual[0] = modificadores;
            uint8_t mantidos = 0;
            for (size_t i = 0; i < n && i < atual.size() - 2; ++i) {
                const uint8_t tecla = teclas[i];
                const uint8_t bit = tecla >= 0x33 && tecla <= 0x38 ? 1u << (tecla - 0x33) : 0;
                if (fn || (atalhos & bit)) mantidos |= bit;
                atual[i + 2] = (mantidos & bit) ? funcao(tecla) : tecla;
            }
            atalhos = mantidos;
            return atual;
        }
    };
}
