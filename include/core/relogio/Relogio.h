#pragma once
#include <ctime>

namespace Relogio {
    constexpr int primeiroAno = 2020;
    constexpr int ultimoAno = sizeof(time_t) == 4 ? 2037 : 2099;

    struct Edicao {
        int hora, minuto, dia, mes, ano;
        int campo = 0;

        explicit Edicao(const tm& local)
            : hora(local.tm_hour), minuto(local.tm_min), dia(local.tm_mday),
              mes(local.tm_mon + 1), ano(local.tm_year + 1900) {}

        bool valida() const {
            return ano >= primeiroAno && ano <= ultimoAno && mes >= 1 && mes <= 12 &&
                   dia >= 1 && dia <= diasNoMes() && hora >= 0 && hora < 24 &&
                   minuto >= 0 && minuto < 60;
        }

        int diasNoMes() const {
            constexpr int dias[] = {31,28,31,30,31,30,31,31,30,31,30,31};
            return dias[mes-1] + (mes == 2 && ano % 4 == 0);
        }

        static int circular(int valor, int passo, int inicio, int fim) {
            valor += passo;
            return valor > fim ? inicio : valor < inicio ? fim : valor;
        }

        void selecionar(int passo) { campo = circular(campo, passo, 0, 4); }

        void ajustar(int passo) {
            switch (campo) {
                case 0: hora = circular(hora, passo, 0, 23); break;
                case 1: minuto = circular(minuto, passo, 0, 59); break;
                case 2: dia = circular(dia, passo, 1, diasNoMes()); break;
                case 3: mes = circular(mes, passo, 1, 12); break;
                case 4: ano = circular(ano, passo, primeiroAno, ultimoAno); break;
            }
            if (dia > diasNoMes()) dia = diasNoMes();
        }

        time_t instante() const {
            if (!valida()) return time_t(-1);
            tm local = {};
            local.tm_year = ano - 1900;
            local.tm_mon = mes - 1;
            local.tm_mday = dia;
            local.tm_hour = hora;
            local.tm_min = minuto;
            local.tm_isdst = -1;
            const auto valor = mktime(&local);
            // mktime pode normalizar silenciosamente valores fora da faixa.
            if (local.tm_year != ano - 1900 || local.tm_mon != mes - 1 || local.tm_mday != dia ||
                local.tm_hour != hora || local.tm_min != minuto) return time_t(-1);
            return valor;
        }
    };

    inline bool valida(const tm& data) {
        return Edicao(data).valida() && data.tm_sec >= 0 && data.tm_sec < 60 &&
               data.tm_wday >= 0 && data.tm_wday < 7;
    }
}
