#pragma once
#include <stdint.h>
#include "Relogio.h"

namespace Tempo {
    constexpr uint64_t segundo = 1000, minuto = 60 * segundo;
    constexpr unsigned quantidade = 3;
    enum Aviso { Nenhum, Alarme1, Alarme2, Alarme3, FimTimer, FimFoco };

    struct Alarme {
        uint8_t hora = 7, minutos = 0, dias = 127, ativo = 0;
        bool valido() const { return hora < 24 && minutos < 60 && dias && dias <= 127 && ativo <= 1; }
        bool coincide(const tm& data) const {
            return ativo && hora == data.tm_hour && minutos == data.tm_min &&
                   (dias & (1 << data.tm_wday));
        }
    };

    struct Preferencias {
        Alarme alarmes[quantidade];
        uint8_t foco = 20;
        // Preserva o tamanho da chave NVS dos firmwares com pausas.
        uint8_t reservado[3] = {};
        bool validas() const {
            for (const auto& a : alarmes) if (!a.valido()) return false;
            return foco && foco <= 90;
        }
    };

    struct PreferenciasV1 {
        Alarme alarmes[4];
        uint8_t foco = 25, curta = 5, longa = 15, sessoes = 4;
        Preferencias migrar() const {
            Preferencias p;
            for (unsigned i = 0; i < quantidade; ++i) p.alarmes[i] = alarmes[i];
            if (foco != 25 || curta != 5 || longa != 15 || sessoes != 4) p.foco = foco;
            return p;
        }
    };

    struct Contagem {
        bool rodando = false;
        uint64_t inicio = 0, acumulado = 0;
        uint64_t decorrido(uint64_t agora) const {
            return acumulado + (rodando ? agora - inicio : 0);
        }
        void alternar(uint64_t agora) {
            acumulado = decorrido(agora);
            inicio = agora;
            rodando = !rodando;
        }
        void zerar() { *this = Contagem{}; }
    };

    struct Motor {
        Preferencias config;
        Contagem cronometro, timer, pomodoro;
        uint32_t duracao = 300;
        uint64_t soneca[quantidade] = {};
        int ultimoDia[quantidade] = {};
        unsigned avisos = 0;

        bool temFuncaoAtiva(bool horaValida) const {
            if (cronometro.rodando || timer.rodando || pomodoro.rodando) return true;
            for (unsigned i = 0; i < quantidade; ++i)
                if (soneca[i] || (horaValida && config.alarmes[i].ativo)) return true;
            return false;
        }

        void sinalizar(Aviso a) { avisos |= 1u << a; }
        Aviso aviso() const {
            for (int i = Alarme1; i <= FimFoco; ++i)
                if (avisos & (1u << i)) return Aviso(i);
            return Nenhum;
        }
        void dispensar(Aviso a, bool adiar, uint64_t agora) {
            avisos &= ~(1u << a);
            if (adiar && a >= Alarme1 && a <= Alarme3)
                soneca[a - Alarme1] = agora + 5 * minuto;
        }
        void verificarHora(const tm& data) {
            if (!Relogio::valida(data)) return;
            const int dia = (data.tm_year + 1900) * 366 + data.tm_yday;
            for (unsigned i = 0; i < quantidade; ++i) {
                if (config.alarmes[i].coincide(data) && ultimoDia[i] != dia) {
                    ultimoDia[i] = dia;
                    sinalizar(Aviso(Alarme1 + i));
                }
            }
        }
        void atualizar(uint64_t agora) {
            for (unsigned i = 0; i < quantidade; ++i) {
                if (soneca[i] && agora >= soneca[i]) {
                    soneca[i] = 0;
                    sinalizar(Aviso(Alarme1 + i));
                }
            }
            if (timer.rodando && timer.decorrido(agora) >= duracao * segundo) {
                timer.zerar();
                sinalizar(FimTimer);
            }
            if (pomodoro.rodando && pomodoro.decorrido(agora) >= config.foco * minuto) {
                pomodoro.zerar();
                sinalizar(FimFoco);
            }
        }
    };
}
