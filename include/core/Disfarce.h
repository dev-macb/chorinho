#pragma once
#include <stdint.h>

namespace Bloqueio {
    enum class Evento { Menu, Entrar, Animar, Sair, Aguardar, Aviso };

    class Controle {
        bool ativo = false;
        bool aguardarTeclado = false;
        uint32_t anterior = 0;
        uint32_t tempo = 0;

    public:
        void iniciar(uint32_t agora, bool bloquear) {
            ativo = bloquear;
            anterior = agora;
            tempo = 0;
            aguardarTeclado = false;
        }

        bool bloqueado() const { return ativo; }
        uint32_t instante() const { return tempo; }
        void pausar(uint32_t agora) { anterior = agora; }

        Evento atualizar(uint32_t agora, bool pressionouG0, bool teclado, bool aviso = false) {
            // O alerta cobre o disfarce sem liberar o menu nem aceitar G0.
            if (aviso) {
                pausar(agora);
                return Evento::Aviso;
            }
            if (pressionouG0) {
                ativo = !ativo;
                anterior = agora;
                tempo = 0;
                aguardarTeclado = teclado;
                return ativo ? Evento::Entrar : Evento::Sair;
            }
            if (ativo) {
                tempo += agora - anterior;
                anterior = agora;
                return Evento::Animar;
            }
            if (aguardarTeclado && teclado) return Evento::Aguardar;
            aguardarTeclado = false;
            return Evento::Menu;
        }
    };
}
