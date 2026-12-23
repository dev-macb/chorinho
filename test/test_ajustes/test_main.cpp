#include <core/sistema/Ajuste.h>
#include <unity.h>
#include <core/energia/Carga.h>
#include <core/conectividade/Radio.h>
#include <core/energia/Inatividade.h>

void setUp() {}
void tearDown() {}

void teste_limites() {
    Ajuste ajuste(5, 80);
    for (int i = 0; i < 25; ++i) ajuste.ajustar(false);
    TEST_ASSERT_EQUAL_INT(5, ajuste.percentual());
    TEST_ASSERT_EQUAL_INT(13, ajuste.intensidade());
    for (int i = 0; i < 25; ++i) ajuste.ajustar(true);
    TEST_ASSERT_EQUAL_INT(100, ajuste.percentual());
    TEST_ASSERT_EQUAL_INT(255, ajuste.intensidade());
}

void teste_previa() {
    Ajuste ajuste(5, 80);
    ajuste.carregar(40);
    ajuste.ajustar(true);
    TEST_ASSERT_TRUE(ajuste.alterado());
    TEST_ASSERT_EQUAL_INT(45, ajuste.percentual());
    ajuste.cancelar();
    TEST_ASSERT_EQUAL_INT(40, ajuste.percentual());
    ajuste.ajustar(false);
    ajuste.confirmar();
    TEST_ASSERT_FALSE(ajuste.alterado());
    ajuste.ajustar(true);
    ajuste.cancelar();
    TEST_ASSERT_EQUAL_INT(35, ajuste.percentual());
}

void teste_preferencias_invalidas() {
    Ajuste ajuste(5, 80);
    const int invalidos[] = {0, 3, 67, 101, 255};
    for (int valor : invalidos) {
        ajuste.carregar(valor);
        TEST_ASSERT_EQUAL_INT(80, ajuste.percentual());
    }
}

void teste_volume() {
    Ajuste volume(0, 30);
    volume.carregar(255);
    TEST_ASSERT_EQUAL_INT(30, volume.percentual());
    volume.carregar(0);
    volume.ajustar(false);
    TEST_ASSERT_EQUAL_INT(0, volume.intensidade());
    volume.ajustar(true);
    TEST_ASSERT_EQUAL_INT(5, volume.percentual());
    volume.cancelar();
    TEST_ASSERT_EQUAL_INT(0, volume.percentual());
    volume.carregar(95);
    volume.ajustar(true);
    volume.confirmar();
    volume.ajustar(true);
    TEST_ASSERT_EQUAL_INT(255, volume.intensidade());
    volume.ajustar(false);
    volume.cancelar();
    TEST_ASSERT_EQUAL_INT(100, volume.percentual());
}

using Evento = Energia::Inatividade::Evento;

void teste_tempo_salvo() {
    Energia::Inatividade tempo;
    tempo.carregar(99);
    TEST_ASSERT_EQUAL_UINT(0, tempo.valor().segundos);
    tempo.ajustar(false);
    TEST_ASSERT_EQUAL_UINT(600, tempo.valor().segundos);
    TEST_ASSERT_TRUE(tempo.atualizar(700000, false) == Evento::Normal);
    tempo.cancelar();
    TEST_ASSERT_FALSE(tempo.alterado());
    tempo.ajustar(true);
    tempo.confirmar();
    TEST_ASSERT_EQUAL_UINT(15, tempo.valor().segundos);
    tempo.ajustar(true);
    tempo.cancelar();
    TEST_ASSERT_EQUAL_UINT(15, tempo.valor().segundos);
}

void teste_despertar() {
    Energia::Inatividade tempo;
    tempo.carregar(15);
    TEST_ASSERT_TRUE(tempo.atualizar(10000, true) == Evento::Normal);
    TEST_ASSERT_TRUE(tempo.atualizar(24999, false) == Evento::Normal);
    TEST_ASSERT_TRUE(tempo.atualizar(25000, false) == Evento::Apagar);
    TEST_ASSERT_TRUE(tempo.atualizar(25001, false) == Evento::Ignorar);
    TEST_ASSERT_TRUE(tempo.atualizar(26000, true) == Evento::Acordar);
    TEST_ASSERT_TRUE(tempo.atualizar(26001, true) == Evento::Ignorar);
    TEST_ASSERT_TRUE(tempo.atualizar(26002, false) == Evento::Normal);
    TEST_ASSERT_TRUE(tempo.atualizar(26003, true) == Evento::Normal);
}

void teste_estouro_relogio() {
    Energia::Inatividade tempo;
    tempo.carregar(30);
    tempo.atualizar(UINT32_MAX - 999, true);
    TEST_ASSERT_TRUE(tempo.atualizar(28999, false) == Evento::Normal);
    TEST_ASSERT_TRUE(tempo.atualizar(29000, false) == Evento::Apagar);
}

namespace {
    using namespace Conectividade;
    struct Simulador {
        bool estados[2] = {};
        bool preferencias[2] = {};
        bool gravar = true;
        int falha = 0;
        int chamadas = 0;
        bool ativo(Radio r) { return estados[int(r)]; }
        bool aplicar(Radio r, bool valor) {
            if (++chamadas == falha) return false;
            estados[int(r)] = valor;
            return true;
        }
        bool salvar(Radio r, bool valor) {
            if (gravar) preferencias[int(r)] = valor;
            return gravar;
        }
    };

    void teste_radios_independentes() {
        Simulador driver;
        TEST_ASSERT_TRUE(alternar(driver, Radio::Wifi) == Resultado::Ok);
        TEST_ASSERT_TRUE(driver.preferencias[0]);
        TEST_ASSERT_FALSE(driver.preferencias[1]);
        TEST_ASSERT_TRUE(alternar(driver, Radio::Ble) == Resultado::Ok);
        TEST_ASSERT_TRUE(alternar(driver, Radio::Wifi) == Resultado::Ok);
        TEST_ASSERT_FALSE(driver.preferencias[0]);
        TEST_ASSERT_TRUE(driver.preferencias[1]);
        TEST_ASSERT_TRUE(driver.ativo(Radio::Ble));
    }

    void teste_falhas_radio() {
        Simulador driver;
        driver.falha = 1;
        TEST_ASSERT_TRUE(alternar(driver, Radio::Ble) == Resultado::FalhaRadio);
        TEST_ASSERT_FALSE(driver.preferencias[1]);
        driver.gravar = false;
        TEST_ASSERT_TRUE(alternar(driver, Radio::Wifi) == Resultado::FalhaGravacao);
        TEST_ASSERT_FALSE(driver.ativo(Radio::Wifi));
        driver.falha = driver.chamadas + 2;
        TEST_ASSERT_TRUE(alternar(driver, Radio::Wifi) == Resultado::FalhaReversao);
        TEST_ASSERT_TRUE(driver.ativo(Radio::Wifi));
    }
}

void teste_usb_ativo() {
    Energia::UsbAtivo usb;
    TEST_ASSERT_FALSE(usb.atualizar(0, false));
    TEST_ASSERT_TRUE(usb.atualizar(50, true));
    TEST_ASSERT_TRUE(usb.atualizar(500, false));
    TEST_ASSERT_TRUE(usb.atualizar(540, true));
    TEST_ASSERT_FALSE(usb.atualizar(1040, false));
    TEST_ASSERT_TRUE(usb.atualizar(UINT32_MAX - 100, true));
    TEST_ASSERT_TRUE(usb.atualizar(50, false));
    TEST_ASSERT_FALSE(usb.atualizar(400, false));
}

void teste_carga_tendencia() {
    Energia::Tendencia t;
    for (int i = 0; i < 15; ++i) TEST_ASSERT_FALSE(t.medir(3700 + i % 3));
    for (int i = 0; i < 5; ++i) t.medir(3750);
    TEST_ASSERT_TRUE(t.medir(3750));
    for (int i = 0; i < 10; ++i) t.medir(3690);
    TEST_ASSERT_FALSE(t.medir(3690));
}

void teste_carga_estavel_e_invalida() {
    Energia::Tendencia t;
    for (int i = 0; i < 5; ++i) t.medir(3800);
    for (int i = 0; i < 5; ++i) t.medir(3840);
    TEST_ASSERT_TRUE(t.medir(3840));
    for (int i = 0; i < 95; ++i) t.medir(3840);
    TEST_ASSERT_FALSE(t.medir(3840));
    for (int i = 0; i < 10; ++i) t.medir(3900);
    TEST_ASSERT_TRUE(t.medir(3900));
    TEST_ASSERT_FALSE(t.medir(0));
    TEST_ASSERT_FALSE(t.medir(4500));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(teste_usb_ativo);
    RUN_TEST(teste_carga_tendencia);
    RUN_TEST(teste_carga_estavel_e_invalida);
    RUN_TEST(teste_radios_independentes);
    RUN_TEST(teste_falhas_radio);
    RUN_TEST(teste_tempo_salvo);
    RUN_TEST(teste_despertar);
    RUN_TEST(teste_estouro_relogio);
    RUN_TEST(teste_volume);
    RUN_TEST(teste_limites);
    RUN_TEST(teste_previa);
    RUN_TEST(teste_preferencias_invalidas);
    return UNITY_END();
}
