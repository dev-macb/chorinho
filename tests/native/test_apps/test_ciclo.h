#pragma once
#include <core/apps/CicloApp.h>

namespace TesteCiclo {
    using Apps::CicloApp;
    constexpr uint64_t esc = 1, enter = 2, letra = uint64_t(1) << 55;

    inline void tecla_do_sistema_espera_soltar() {
        CicloApp ciclo;
        ciclo.abrir(0, enter);
        TEST_ASSERT_TRUE(ciclo.lerTeclas(enter) == 0);
        TEST_ASSERT_TRUE(ciclo.lerTeclas(enter | letra) == letra);
        TEST_ASSERT_TRUE(ciclo.bloqueada(enter) && !ciclo.bloqueada(letra));
        TEST_ASSERT_TRUE(ciclo.lerTeclas(letra) == 0);
        TEST_ASSERT_FALSE(ciclo.bloqueada(enter));
        TEST_ASSERT_TRUE(ciclo.lerTeclas(enter) == enter);

        // O Esc que fecha um aviso continua pressionado quando o app volta.
        ciclo.suspender(100, 0);
        ciclo.retomar(200, esc);
        TEST_ASSERT_TRUE(ciclo.lerTeclas(esc) == 0);
        TEST_ASSERT_TRUE(ciclo.bloqueada(esc));
        ciclo.lerTeclas(0);
        TEST_ASSERT_TRUE(ciclo.lerTeclas(esc) == esc);
        TEST_ASSERT_FALSE(ciclo.bloqueada(esc));
    }

    inline void tempo_ignora_as_pausas() {
        CicloApp ciclo;
        // O contador de milissegundos volta a zero durante a sessão.
        const uint32_t inicio = UINT32_MAX - 49;
        ciclo.abrir(inicio, 0);
        TEST_ASSERT_EQUAL_UINT(100, ciclo.tempo(inicio + 100));
        ciclo.suspender(inicio + 100, 0);
        TEST_ASSERT_TRUE(ciclo.suspenso());
        TEST_ASSERT_EQUAL_UINT(100, ciclo.tempo(inicio + 5000));
        ciclo.retomar(inicio + 5000, 0);
        TEST_ASSERT_FALSE(ciclo.suspenso());
        TEST_ASSERT_EQUAL_UINT(120, ciclo.tempo(inicio + 5020));
    }

    inline void dt_respeita_intervalo_e_limite() {
        CicloApp ciclo;
        ciclo.abrir(0, 0);
        ciclo.concluirAbertura(1000);
        TEST_ASSERT_EQUAL_UINT(0, ciclo.avancar(1033));
        TEST_ASSERT_EQUAL_UINT(34, ciclo.avancar(1034));
        TEST_ASSERT_EQUAL_UINT(0, ciclo.avancar(1067));
        TEST_ASSERT_EQUAL_UINT(100, ciclo.avancar(2000));
        ciclo.suspender(2010, 0);
        ciclo.retomar(9000, 0);
        TEST_ASSERT_EQUAL_UINT(0, ciclo.avancar(9010));
        TEST_ASSERT_EQUAL_UINT(40, ciclo.avancar(9040));
    }
}
