#include <unity.h>
#include "ApiFalsa.h"
#include <cstdlib>
#include <initializer_list>

using Apps::MotorLua;
using ApiFalsa::registro;

void setUp() {}
void tearDown() {}

namespace {
    constexpr Apps::Limites limites{64 * 1024, 2000, 250};

    void conferir(bool ok, const MotorLua& motor) {
        TEST_ASSERT_TRUE_MESSAGE(ok, motor.erro() ? motor.erro() : "falha sem mensagem");
    }

    void iniciar(MotorLua& motor, const char* antes = "", uint32_t semente = 7) {
        conferir(ApiFalsa::abrir(motor, antes, semente), motor);
        conferir(motor.chamar("iniciar"), motor);
        conferir(motor.chamar("desenhar"), motor);
    }

    void tecla(MotorLua& motor, const char* nome) {
        conferir(motor.tecla(nome, nullptr), motor);
        conferir(motor.chamar("desenhar"), motor);
    }

    void passar(MotorLua& motor, float segundos, float dt = 1 / 30.0f) {
        for (float t = 0; t < segundos; t += dt) {
            bool desenhar = false;
            conferir(motor.atualizar(dt, desenhar), motor);
            if (desenhar) conferir(motor.chamar("desenhar"), motor);
        }
    }

    bool naTela(const char* texto) {
        for (const auto& t : registro().textos)
            if (t == texto) return true;
        return false;
    }

    // A rolagem mais recente é a primeira linha do histórico depois do título.
    int ultimoTotal(MotorLua& motor, const char* combinacao) {
        tecla(motor, "h");
        const std::string linha = registro().textos.size() > 2 ? registro().textos[1] : "";
        tecla(motor, "h");
        const std::string prefixo = std::string(combinacao) + ": ";
        TEST_ASSERT_TRUE_MESSAGE(linha.compare(0, prefixo.size(), prefixo) == 0, linha.c_str());
        return atoi(linha.c_str() + prefixo.size());
    }
}

void regras_do_jogo() {
    MotorLua motor(limites);
    conferir(ApiFalsa::abrir(motor, R"lua(
local r = require("regras")
local function confere(valores, lados, total, aviso, festa)
  local t, a, f = r.avaliar(valores, lados)
  assert(t == total and a == aviso and f == festa, table.concat(valores, " "))
end
confere({3}, 6, 3, nil, false)
confere({6}, 6, 6, "Máximo!", false)
confere({2, 5}, 6, 7, nil, false)
confere({2, 2}, 6, 4, "Todos iguais!", false)
confere({6, 6}, 6, 12, "Máximo!", true)
confere({4, 4, 4}, 20, 12, "Todos iguais!", true)
confere({4, 4, 5}, 20, 13, nil, false)
assert(not r.suspense({6}, 6))
assert(not r.suspense({2, 2}, 6) and r.suspense({6, 1}, 6))
assert(r.suspense({2, 2, 5}, 6) and not r.suspense({2, 3, 3}, 6))
for _, lados in ipairs(r.lados) do
  local visto = {}
  for _ = 1, 400 do
    local v = r.sortear(6, lados)
    assert(#v == 6)
    for _, x in ipairs(v) do
      assert(math.type(x) == "integer" and x >= 1 and x <= lados)
      visto[x] = true
    end
  end
  for x = 1, lados do assert(visto[x], "face nunca sorteada") end
end
)lua"), motor);
}

void rola_todas_as_combinacoes() {
    MotorLua motor(limites);
    iniciar(motor);
    const int lados[] = {6, 8, 10, 12, 20, 4};
    tecla(motor, "esquerda");
    tecla(motor, "esquerda");
    tecla(motor, "esquerda");
    unsigned maisDesenhos = 0;
    for (int n = 1; n <= 6; ++n) {
        for (int l : lados) {
            char nome[8];
            snprintf(nome, sizeof nome, "%dD%d", n, l);
            TEST_ASSERT_TRUE_MESSAGE(naTela(nome), nome);
            for (int vez = 0; vez < 6; ++vez) {
                tecla(motor, "enter");
                TEST_ASSERT_TRUE(naTela("Enter: mostrar"));
                // Trocar a combinação no meio da rolagem não tem efeito.
                tecla(motor, "direita");
                passar(motor, 0.5f);
                const unsigned antes = registro().desenhos;
                conferir(motor.chamar("desenhar"), motor);
                maisDesenhos = std::max(maisDesenhos, registro().desenhos - antes);
                passar(motor, 2.6f);
                TEST_ASSERT_FALSE(naTela("Enter: mostrar"));
                const int total = ultimoTotal(motor, nome);
                TEST_ASSERT_TRUE_MESSAGE(total >= n && total <= n * l, nome);
                TEST_ASSERT_TRUE_MESSAGE((total == n * l) == naTela("Máximo!"), nome);
            }
            tecla(motor, "cima");
        }
        tecla(motor, "direita");
    }
    char resumo[96];
    snprintf(resumo, sizeof resumo, "Ventura: pico de %u bytes, até %u desenhos por quadro",
             unsigned(motor.memoriaMaxima()), maisDesenhos);
    TEST_MESSAGE(resumo);
}

void enter_mostra_o_resultado_na_hora() {
    MotorLua motor(limites);
    iniciar(motor);
    tecla(motor, "espaco");
    passar(motor, 0.2f);
    tecla(motor, "espaco");
    TEST_ASSERT_FALSE(naTela("Enter: mostrar"));
    ultimoTotal(motor, "3D6");
}

void historico_guarda_dez() {
    MotorLua motor(limites);
    iniciar(motor);
    tecla(motor, "h");
    TEST_ASSERT_TRUE(naTela("Nenhuma rolagem ainda"));
    tecla(motor, "h");
    for (int i = 0; i < 24; ++i) tecla(motor, "enter");
    tecla(motor, "h");
    // Título, dez linhas e rodapé.
    TEST_ASSERT_EQUAL_UINT(12, registro().textos.size());
}

void dados_salvos_estranhos_sao_ignorados() {
    // Substitui a leitura antes de o jogo começar.
    const char* const padrao[] = {
        "salvos.ler = function() return nil end ",
        "salvos.ler = function() return {versao = 2, quantos = 5, tipo = 6} end ",
        "salvos.ler = function() return {versao = 1, quantos = 7, tipo = 'x', recordes = 3} end ",
        "salvos.ler = function() return {versao = 1, quantos = 2.5, recordes = {['3D6'] = 99}} end "
    };
    for (const char* codigo : padrao) {
        MotorLua motor(limites);
        iniciar(motor, codigo);
        TEST_ASSERT_TRUE_MESSAGE(naTela("3D6"), codigo);
        TEST_ASSERT_FALSE_MESSAGE(naTela("Recorde 99"), codigo);
    }
    MotorLua motor(limites);
    iniciar(motor, "salvos.ler = function() return {versao = 1, quantos = 5, tipo = 6, recordes = {['5D20'] = 77}} end ");
    TEST_ASSERT_TRUE(naTela("5D20") && naTela("Recorde 77"));
}

void grava_so_quando_muda() {
    MotorLua motor(limites);
    registro().gravacoes = 0;
    iniciar(motor);
    conferir(motor.chamar("encerrar"), motor);
    TEST_ASSERT_EQUAL_UINT(0, registro().gravacoes);
    tecla(motor, "direita");
    conferir(motor.chamar("encerrar"), motor);
    TEST_ASSERT_EQUAL_UINT(1, registro().gravacoes);
    tecla(motor, "enter");
    tecla(motor, "enter");
    TEST_ASSERT_EQUAL_UINT(2, registro().gravacoes);
}

void duzentas_rolagens_sem_acumular_memoria() {
    MotorLua motor(limites);
    iniciar(motor);
    for (int i = 0; i < 3; ++i) tecla(motor, "direita");
    size_t maiorNoInicio = 0, maiorNoFim = 0;
    for (int i = 0; i < 200; ++i) {
        tecla(motor, "enter");
        // Quadros no maior intervalo permitido pela API.
        passar(motor, 3.2f, 0.1f);
        auto& maior = i < 100 ? maiorNoInicio : maiorNoFim;
        maior = std::max(maior, motor.memoriaUsada());
    }
    TEST_ASSERT_TRUE(maiorNoFim <= maiorNoInicio + 2048);
    TEST_ASSERT_TRUE(registro().totalCores <= 16);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(regras_do_jogo);
    RUN_TEST(rola_todas_as_combinacoes);
    RUN_TEST(enter_mostra_o_resultado_na_hora);
    RUN_TEST(historico_guarda_dez);
    RUN_TEST(dados_salvos_estranhos_sao_ignorados);
    RUN_TEST(grava_so_quando_muda);
    RUN_TEST(duzentas_rolagens_sem_acumular_memoria);
    return UNITY_END();
}
