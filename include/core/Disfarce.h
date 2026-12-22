#pragma once
#include "Passeio.h"

namespace Bloqueio {
    enum class Evento { Menu, Entrar, Animar, Sair, Aguardar };

    class Controle {
        bool ativo = false;
        bool aguardarTeclado = false;
        uint32_t anterior = 0;
        uint32_t tempo = 0;

    public:
        uint32_t instante() const { return tempo; }

        Evento atualizar(uint32_t agora, bool pressionouG0, bool teclado) {
            if (pressionouG0) {
                ativo = !ativo;
                anterior = agora;
                tempo = 0;
                aguardarTeclado = teclado;
                return ativo ? Evento::Entrar : Evento::Sair;
            }
            if (ativo) {
                tempo = (tempo + (agora - anterior)) % Passeio::periodo;
                anterior = agora;
                return Evento::Animar;
            }
            if (aguardarTeclado && teclado) return Evento::Aguardar;
            aguardarTeclado = false;
            return Evento::Menu;
        }
    };
}
