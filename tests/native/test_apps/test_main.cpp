#include <unity.h>
#include <services/apps/MotorLua.h>
#include <ui/telas/apps/ScriptTeste.h>
#include <lua.hpp>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "test_ciclo.h"
#include "test_formatos.h"

using Apps::MotorLua;

void setUp() {}
void tearDown() {}

namespace {
    constexpr Apps::Limites limites{64 * 1024, 2000, 250};
    unsigned desenhos, sons;

    uint32_t relogio() {
        using namespace std::chrono;
        return uint32_t(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    }

    bool abrir(MotorLua& motor, const char* codigo, MotorLua::Registrar registrar = nullptr) {
        return motor.abrir(codigo, strlen(codigo), "=principal.lua", relogio, 7, registrar);
    }

    int contarDesenho(lua_State*) { ++desenhos; return 0; }
    int contarSom(lua_State*) { ++sons; return 0; }

    void apiFalsa(lua_State* L) {
        lua_newtable(L);
        for (const char* nome : {"limpar", "retangulo", "circulo", "texto"}) {
            lua_pushcfunction(L, contarDesenho);
            lua_setfield(L, -2, nome);
        }
        lua_setglobal(L, "tela");
        lua_newtable(L);
        lua_pushcfunction(L, contarSom);
        lua_setfield(L, -2, "tom");
        lua_setglobal(L, "som");
        lua_newtable(L);
        lua_setglobal(L, "cor");
    }

    // O código usa "assert" para conferir o próprio resultado.
    void aceita(const char* codigo) {
        MotorLua motor(limites);
        const bool ok = abrir(motor, codigo);
        TEST_ASSERT_TRUE_MESSAGE(ok, motor.erro() ? motor.erro() : codigo);
    }

    void recusa(const char* codigo, const char* trecho) {
        MotorLua motor(limites);
        TEST_ASSERT_FALSE_MESSAGE(abrir(motor, codigo), codigo);
        TEST_ASSERT_NOT_NULL_MESSAGE(strstr(motor.erro(), trecho), motor.erro());
    }
}

void anima_os_seis_dados() {
    MotorLua motor(limites);
    TEST_ASSERT_TRUE_MESSAGE(abrir(motor, TesteLua::scriptDados, apiFalsa), motor.erro());
    const size_t depoisDeAbrir = motor.memoriaUsada();
    desenhos = sons = 0;
    TEST_ASSERT_TRUE(motor.chamar("iniciar"));
    bool desenhar = false;
    for (int i = 0; i < 3000; ++i) {
        TEST_ASSERT_TRUE_MESSAGE(motor.atualizar(0.033f, desenhar), motor.erro());
        TEST_ASSERT_TRUE(desenhar);
        TEST_ASSERT_TRUE_MESSAGE(motor.chamar("desenhar"), motor.erro());
    }
    TEST_ASSERT_TRUE(sons > 180 && desenhos > 3000 * 9);
    char resumo[96];
    snprintf(resumo, sizeof resumo, "Lua: %u bytes ao abrir, pico de %u",
             unsigned(depoisDeAbrir), unsigned(motor.memoriaMaxima()));
    TEST_MESSAGE(resumo);
}

void erros_forcados_devolvem_o_controle() {
    for (const auto& caso : TesteLua::casos) {
        MotorLua motor(limites);
        const auto inicio = relogio();
        TEST_ASSERT_FALSE_MESSAGE(abrir(motor, caso.codigo), caso.nome);
        TEST_ASSERT_NOT_NULL_MESSAGE(motor.erro(), caso.nome);
        TEST_ASSERT_TRUE_MESSAGE(relogio() - inicio < 3000, caso.nome);
        TEST_ASSERT_TRUE_MESSAGE(motor.memoriaMaxima() <= limites.memoria, caso.nome);
    }
}

void tempo_vale_por_chamada() {
    MotorLua motor(limites);
    TEST_ASSERT_TRUE(abrir(motor, "function tecla(n) if n == 'enter' then while true do pcall(error) end end end"));
    TEST_ASSERT_TRUE(motor.tecla("a", "a"));
    TEST_ASSERT_FALSE(motor.tecla("enter", nullptr));
    TEST_ASSERT_TRUE(motor.estourouTempo());
    // Depois de um erro, o app não volta a executar.
    TEST_ASSERT_FALSE(motor.tecla("a", "a"));
}

void memoria_volta_a_zero() {
    MotorLua motor(limites);
    for (int i = 0; i < 50; ++i) {
        TEST_ASSERT_TRUE(abrir(motor, TesteLua::scriptDados, apiFalsa));
        TEST_ASSERT_TRUE(motor.chamar("iniciar"));
        motor.fechar();
        TEST_ASSERT_EQUAL_UINT(0, motor.memoriaUsada());
    }
    // Qualquer ponto da abertura pode ficar sem memória.
    for (size_t limite = 0; limite < 24 * 1024; limite += 256) {
        MotorLua pequeno(Apps::Limites{limite, 2000, 250});
        abrir(pequeno, TesteLua::scriptDados, apiFalsa);
        pequeno.fechar();
        TEST_ASSERT_EQUAL_UINT(0, pequeno.memoriaUsada());
    }
}

void ambiente_restrito() {
    aceita("assert(not io and not os and not debug and not package and not coroutine and not require)");
    aceita("assert(not load and not loadfile and not dofile and not collectgarbage and not string.dump)");
    aceita("assert(math.maxinteger == 2147483647 and 7 // 2 == 3 and utf8.len('ação') == 4)");
    aceita("local t = setmetatable({}, {__index = {a = 1}}) assert(t.a == 1)");
    aceita("assert(getmetatable('') == false)");
    recusa("setmetatable({}, {__gc = function() end})", "__gc");
    recusa("setmetatable('', {})", "table expected");
    recusa("local x = = 1", "principal.lua:1:");
    recusa("\x1bLua", "binary chunk");
    recusa("error()", "erro sem mensagem");
    recusa("error({})", "erro sem mensagem");
}

void chamada_curta_confere_o_prazo_ao_voltar() {
    static uint32_t ms;
    ms = 0;
    const auto relogioControlado = [] { return ms; };
    const auto registrar = [](lua_State* L) {
        lua_pushcfunction(L, [](lua_State*) { ms += 251; return 0; });
        lua_setglobal(L, "operacaoC");
    };
    const char codigo[] = "function tecla() operacaoC() end";
    MotorLua motor(limites);
    TEST_ASSERT_TRUE(motor.abrir(codigo, sizeof codigo - 1, "=principal.lua", relogioControlado, 7, registrar));
    TEST_ASSERT_FALSE(motor.tecla("enter", ""));
    TEST_ASSERT_TRUE(motor.estourouTempo());
    TEST_ASSERT_NOT_NULL(strstr(motor.erro(), "tempo esgotado"));
}

#include "test_api_lua.h"

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(anima_os_seis_dados);
    RUN_TEST(erros_forcados_devolvem_o_controle);
    RUN_TEST(tempo_vale_por_chamada);
    RUN_TEST(memoria_volta_a_zero);
    RUN_TEST(ambiente_restrito);
    RUN_TEST(chamada_curta_confere_o_prazo_ao_voltar);
    RUN_TEST(TesteCiclo::tecla_do_sistema_espera_soltar);
    RUN_TEST(TesteCiclo::tempo_ignora_as_pausas);
    RUN_TEST(TesteCiclo::dt_respeita_intervalo_e_limite);
    RUN_TEST(TesteFormatos::manifesto_limites);
    RUN_TEST(TesteFormatos::manifesto_formatos_invalidos);
    RUN_TEST(TesteFormatos::config_padrao_e_serializacao);
    RUN_TEST(TesteFormatos::catalogo_situacoes_e_ordem);
    RUN_TEST(TesteFormatos::catalogo_avisa_excesso);
    RUN_TEST(TesteFormatos::visibilidade_respeita_ids_e_limite);
    RUN_TEST(TesteFormatos::remocao_esquece_o_app);
    RUN_TEST(TesteApiLua::callbacks_e_desenho);
    RUN_TEST(TesteApiLua::require_cache_e_erros);
    RUN_TEST(TesteApiLua::argumentos_invalidos);
    RUN_TEST(TesteApiLua::som_e_dados_entre_sessoes);
    RUN_TEST(TesteApiLua::salvos_recusa_formatos_invalidos);
    RUN_TEST(TesteApiLua::recupera_backup_da_gravacao);
    RUN_TEST(TesteApiLua::texto_preserva_original_em_falhas_e_permite_repetir);
    RUN_TEST(TesteApiLua::formatos_do_editor_salvam_com_utf8_e_quebras_intactas);
    RUN_TEST(TesteApiLua::apaga_dados_e_copias);
    RUN_TEST(TesteApiLua::leitura_distingue_as_falhas);
    return UNITY_END();
}
