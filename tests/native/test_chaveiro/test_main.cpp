#include <unity.h>
#include <services/apps/ApiLua.h>
#include <services/apps/MotorLua.h>
#include <services/apps/SalvosLua.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using Apps::ApiLua;
using Apps::MotorLua;

void setUp() {}
void tearDown() {}

namespace {
    // As estruturas da VM ocupam mais memória por ponteiro no host de 64 bits.
    constexpr Apps::Limites limites{(sizeof(void*) > 4 ? 96u : 64u) * 1024, 2000, 250};
    constexpr uint16_t claro = 0xe77e, metal = 0x001f;
    constexpr int base = 113;

    // Quadro mínimo: guarda os textos e pinta os retângulos cheios.
    std::vector<std::string> textos;
    uint16_t pixels[Apps::alturaQuadro][Apps::larguraQuadro];
    bool textoFora;

    int largura(const char* texto, int tamanho) {
        int total = 0;
        for (; *texto; ++texto) total += (*texto & 0xc0) != 0x80 ? 6 * tamanho : 0;
        return total;
    }

    void desenhar(const ApiLua::Desenho& d) {
        using Forma = ApiLua::Forma;
        if (d.forma == Forma::Limpar) {
            textos.clear();
            textoFora = false;
            for (auto& linha : pixels) std::fill(std::begin(linha), std::end(linha), d.cor);
        } else if (d.forma == Forma::Texto) {
            textos.emplace_back(d.texto);
            if (d.x < 0 || d.y < 0 || d.x + largura(d.texto, d.a) > Apps::larguraQuadro || d.y > 102) textoFora = true;
        } else if (d.forma == Forma::Retangulo && d.cheio) {
            for (int y = std::max(0, d.y); y < std::min<int>(Apps::alturaQuadro, d.y + d.b); ++y)
                for (int x = std::max(0, d.x); x < std::min<int>(Apps::larguraQuadro, d.x + d.a); ++x)
                    pixels[y][x] = d.cor;
        }
    }

    uint32_t relogio() {
        using namespace std::chrono;
        return uint32_t(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    }

    std::string lerArquivo(const std::string& nome) {
        std::string raiz = __FILE__;
        raiz.erase(raiz.find_last_of("/\\") + 1);
        std::string texto;
        for (const auto& pasta : {std::string(), raiz + "../../../"}) {
            FILE* f = fopen((pasta + "exemplos/apps/chaveiro/" + nome).c_str(), "rb");
            if (!f) continue;
            char bloco[1024];
            for (size_t n; (n = fread(bloco, 1, sizeof bloco, f)) > 0;) texto.append(bloco, n);
            fclose(f);
            break;
        }
        return texto;
    }

    const char* lerModulo(const char* nome, Apps::CodigoLua& codigo) {
        const auto texto = lerArquivo(std::string("lib/") + nome + ".lua");
        if (texto.empty() || texto.size() > Apps::limiteModulo) return "módulo indisponível";
        codigo.tamanho = texto.size();
        codigo.texto.reset(new char[codigo.tamanho]);
        memcpy(codigo.texto.get(), texto.data(), codigo.tamanho);
        return nullptr;
    }

    struct Sessao {
        Apps::DadosSalvos salvos;
        ApiLua api{{0x0882, claro, 0x8cb3, 0x3dff, 0xfd20, 0x47ec, 0xf986},
            desenhar, largura, [](const char*) { return false; }, relogio, lerModulo, [](const char*, size_t) {},
            false, true, 0, nullptr, nullptr, &salvos};
        MotorLua motor{limites};

        explicit Sessao(const std::string& json = "", const std::string& codigo = lerArquivo("principal.lua")) {
            if (!json.empty()) salvos.json = json;
            TEST_ASSERT_FALSE_MESSAGE(codigo.empty(), "principal.lua ausente");
            conferir(motor.abrir(codigo.data(), codigo.size(), "@principal.lua", relogio, 7, ApiLua::registrar, &api));
        }
        void conferir(bool ok) {
            TEST_ASSERT_TRUE_MESSAGE(ok, motor.erro() ? motor.erro() : "falha sem mensagem");
        }
        void quadro() {
            conferir(motor.chamar("desenhar"));
            TEST_ASSERT_FALSE_MESSAGE(textoFora, "texto fora da tela");
        }
        Sessao& iniciar() {
            conferir(motor.iniciar());
            api.carregando = false;
            quadro();
            return *this;
        }
        void tecla(const char* nome, const char* caractere = "") {
            conferir(motor.tecla(nome, caractere));
            quadro();
        }
        void teclas(const char* nome, int vezes) { while (vezes-- > 0) tecla(nome); }
        void digitar(const char* texto) {
            for (; *texto; ++texto) {
                const char c[] = {*texto, 0};
                tecla(*texto == ' ' ? "espaco" : c, c);
            }
        }
        void menu(int opcao) {
            tecla("m", "m");
            teclas("baixo", opcao);
            tecla("enter");
        }
        // A partir do primeiro formato da lista.
        void formato(int posicao) {
            menu(1);
            teclas("baixo", posicao);
            tecla("enter");
        }
        void salvar(const char* nome) {
            menu(2);
            teclas("apagar", 12);
            digitar(nome);
            tecla("enter");
        }
        void passar(float segundos) {
            for (float t = 0; t < segundos; t += 0.1f) {
                bool mudou = false;
                conferir(motor.atualizar(0.1f, mudou));
                if (mudou) quadro();
            }
        }
    };

    bool naTela(const std::string& texto) { return std::find(textos.begin(), textos.end(), texto) != textos.end(); }
    bool contem(const std::string& json, const char* trecho) { return json.find(trecho) != std::string::npos; }

    int altura(int x, uint16_t cor) {
        int total = 0;
        for (const auto& linha : pixels) total += linha[x] == cor;
        return total;
    }
}

void contas_da_chave() {
    Sessao s("", R"lua(
local F, C = require("formatos"), require("chave")
assert(#F == 17 and F.livre == 17)
local nomes = {}
for i, f in ipairs(F) do
  assert(not nomes[f.nome], "nome repetido")
  nomes[f.nome] = f
  for ajuste = -10, 10, 5 do
    local k = C.escala(ajuste)
    assert(C.topo(f, k) >= 24, f.nome .. " não cabe na altura")
    -- O corte mais fundo não atravessa a lâmina, e um passo muda ao menos dois pixels.
    assert((f.maior - f.menor) * f.passo < f.altura, f.nome)
    assert(f.passo * k >= 2, f.nome)
    local avanco = 0
    for c = 1, f.cortes do
      local novo = C.avancar(f, k, c, avanco)
      assert(C.cabe(f, k, c, novo), f.nome)
      if novo > avanco then assert(C.cabe(f, k, c - 1, novo), "sem guia em " .. f.nome) end
      avanco = novo
    end
    for c = f.cortes, 1, -1 do
      avanco = C.avancar(f, k, c, avanco)
      assert(C.cabe(f, k, c, avanco), f.nome)
    end
    assert(avanco == 0)
  end
end
-- 20 mm ocupam cerca de 190 pixels, e o ajuste vai de 5% em 5%.
assert(math.abs(20 * C.escala(0) - 190.2) < 0.5)
assert(math.abs(C.escala(10) / C.escala(0) - 1.05) < 0.001)

local sc4, k = nomes["SC4"], C.escala(0)
assert(math.abs(sc4.primeiro - 5.867) < 0.01 and math.abs(sc4.altura - 8.509) < 0.01)
local cortes = {3, 5, 2, 6, 4, 1}
for i, c in ipairs(cortes) do
  local x = C.centro(sc4, k, i, 0)
  assert(math.abs(C.profundidade(sc4, k, cortes, x, 0) - c * sc4.passo * k) <= 0.51)
end
assert(C.profundidade(sc4, k, C.novosCortes(sc4), 100, 0) == 0)
assert(C.saltoRaro(sc4, {0, 8, 5, 5, 5, 5}, 1) and not C.saltoRaro(sc4, {0, 7, 5, 5, 5, 5}, 1))
assert(C.cortesValidos(sc4, cortes) and not C.cortesValidos(sc4, {1, 2}))
assert(not C.cortesValidos(sc4, {1, 2, 3, 4, 5, 10}) and not C.cortesValidos(sc4, {1, 2, 3, 4, 5, 1.5}))

-- Limites do formato livre: todos os cortes aparecem em algum avanço.
local livre = F[F.livre]
for _, m in ipairs({{8, 1200, 600, 870, 120}, {8, 200, 600, 500, 120}, {8, 1200, 200, 870, 20}, {3, 200, 200, 500, 20}}) do
  F.usarMedidas(m)
  for ajuste = -10, 10, 10 do
    local e, avanco = C.escala(ajuste), 0
    for c = 1, livre.cortes do
      avanco = C.avancar(livre, e, c, avanco)
      assert(C.cabe(livre, e, c, avanco))
    end
    for c = livre.cortes, 1, -1 do
      avanco = C.avancar(livre, e, c, avanco)
      assert(C.cabe(livre, e, c, avanco))
    end
  end
end
)lua");
}

void desenha_o_corte_em_tamanho_real() {
    Sessao s;
    s.iniciar();
    // SC4 é o terceiro da lista. O primeiro corte fica a 5,87 mm do ombro.
    s.formato(2);
    TEST_ASSERT_TRUE(naTela("SC4"));
    const int x = 60;
    TEST_ASSERT_EQUAL_INT(0, altura(x, claro));
    const int lamina = altura(x, metal);
    TEST_ASSERT_INT_WITHIN(1, 82, lamina);
    s.teclas("baixo", 9);
    // Nove passos de 0,381 mm, a 9,51 pixels por milímetro.
    TEST_ASSERT_INT_WITHIN(1, 33, lamina - altura(x, metal));
    TEST_ASSERT_EQUAL_HEX16(metal, pixels[base][x]);
    s.tecla("baixo");
    TEST_ASSERT_TRUE(naTela("Vai de 0 a 9"));
    s.tecla("apagar");
    TEST_ASSERT_EQUAL_INT(lamina, altura(x, metal));
}

void chave_longa_avanca_e_volta() {
    Sessao s;
    s.iniciar();
    s.formato(2);
    s.digitar("35264");
    TEST_ASSERT_TRUE(naTela("< Deslize 2 cortes"));
    s.digitar("1");
    TEST_ASSERT_TRUE(naTela("Ponta"));
    s.teclas("esquerda", 5);
    TEST_ASSERT_TRUE(naTela("Volte ao ombro >"));
    s.passar(2);
    TEST_ASSERT_TRUE(naTela("M: menu"));
    s.salvar("Casa");
    TEST_ASSERT_TRUE(naTela("Salva: Casa"));
    s.menu(3);
    TEST_ASSERT_TRUE(naTela("Casa") && naTela("SC4 3-5-2-6-4-1"));
}

void todos_os_formatos_abrem() {
    for (int i = 0; i < 17; ++i) {
        Sessao s;
        s.iniciar();
        s.formato(i);
        if (i == 16) {
            TEST_ASSERT_TRUE(naTela("Altura da lâmina"));
            s.tecla("enter");
        }
        for (int c = 0; c < 8; ++c) {
            s.teclas("baixo", 11);
            s.tecla("direita");
        }
        s.salvar("Nome longo 12");
        s.menu(3);
        TEST_ASSERT_TRUE(naTela("Nome longo 1"));
    }
}

void salva_abre_substitui_e_exclui() {
    Sessao s;
    s.iniciar();
    s.formato(2);
    s.digitar("111111");
    s.salvar("Casa M");
    s.formato(0);
    s.salvar("Sala");
    s.menu(3);
    s.tecla("enter");
    TEST_ASSERT_TRUE(naTela("Casa M") && naTela("SC4"));
    // Abrir preenche o nome, e salvar de novo substitui.
    s.digitar("9");
    s.menu(2);
    s.tecla("enter");
    s.menu(3);
    TEST_ASSERT_TRUE(naTela("SC4 9-1-1-1-1-1") && naTela("Sala"));
    s.tecla("apagar");
    TEST_ASSERT_TRUE(naTela("Apagar de novo: confirma"));
    s.tecla("baixo");
    s.tecla("apagar");
    TEST_ASSERT_TRUE(naTela("Casa M") && naTela("Sala"));
    s.tecla("apagar");
    TEST_ASSERT_TRUE(naTela("Casa M"));
    TEST_ASSERT_FALSE(naTela("Sala"));
    s.tecla("apagar");
    s.tecla("apagar");
    TEST_ASSERT_TRUE(naTela("Nenhuma chave salva"));
}

void continua_de_onde_parou() {
    Sessao primeira;
    primeira.iniciar();
    primeira.formato(16);
    primeira.teclas("direita", 3);
    primeira.tecla("baixo");
    primeira.tecla("direita");
    TEST_ASSERT_TRUE(naTela("< 6,1 mm >"));
    primeira.tecla("enter");
    primeira.digitar("12345678");
    primeira.salvar("Portao");
    primeira.menu(4);
    primeira.teclas("direita", 3);
    TEST_ASSERT_TRUE(naTela("< 1,5% >"));
    primeira.tecla("enter");
    primeira.salvos.pendente = false;
    primeira.conferir(primeira.motor.chamar("encerrar"));
    TEST_ASSERT_TRUE(primeira.salvos.pendente);

    Sessao segunda(primeira.salvos.json);
    segunda.iniciar();
    TEST_ASSERT_TRUE(naTela("Livre"));
    segunda.menu(4);
    TEST_ASSERT_TRUE(naTela("< 1,5% >"));
    segunda.tecla("enter");
    segunda.menu(3);
    TEST_ASSERT_TRUE(naTela("Livre 1-2-3-4-5-6-7-8"));
    segunda.tecla("enter");
    // Sem mudança depois da gravação, sair não grava outra vez.
    segunda.passar(2.5f);
    TEST_ASSERT_TRUE(contem(segunda.salvos.json, "610"));
    segunda.salvos.pendente = false;
    segunda.conferir(segunda.motor.chamar("encerrar"));
    TEST_ASSERT_FALSE(segunda.salvos.pendente);
}

void vinte_chaves_cabem_no_limite() {
    Sessao s;
    s.iniciar();
    s.formato(16);
    s.teclas("direita", 3);
    for (int i = 0; i < 3; ++i) {
        s.tecla("baixo");
        s.teclas("direita", 60);
    }
    s.tecla("baixo");
    s.teclas("direita", 20);
    s.tecla("enter");
    s.digitar("99999999");
    // Aspas ocupam dois bytes no JSON.
    for (int i = 0; i < 20; ++i) {
        const std::string nome = std::string(11, '"') + char('a' + i);
        s.salvar(nome.c_str());
        TEST_ASSERT_TRUE_MESSAGE(naTela("Salva: " + nome), "a gravação foi recusada");
    }
    s.salvar("Mais uma");
    TEST_ASSERT_TRUE(naTela("Limite de 20 chaves"));
    TEST_ASSERT_TRUE(s.salvos.json.size() <= Apps::limiteSalvos);
    Sessao outra(s.salvos.json);
    outra.iniciar();
    outra.menu(3);
    outra.tecla("cima");
    TEST_ASSERT_TRUE(naTela(std::string(11, '"') + 't'));
    char resumo[96];
    snprintf(resumo, sizeof resumo, "Chaveiro: 20 chaves em %u bytes, pico de %u bytes na VM",
             unsigned(s.salvos.json.size()), unsigned(std::max(s.motor.memoriaMaxima(), outra.motor.memoriaMaxima())));
    TEST_MESSAGE(resumo);
}

void dados_estranhos_sao_ignorados() {
    const char* const casos[] = {
        "[]", "{\"versao\":2,\"ajuste\":5}", "{\"versao\":1,\"ajuste\":11,\"atual\":3,\"chaves\":\"x\"}",
        "{\"versao\":1,\"ajuste\":0.5,\"atual\":{\"nome\":\"\",\"formato\":\"SC4\",\"cortes\":[1,2]}}",
        "{\"versao\":1,\"atual\":{\"nome\":\"\",\"formato\":\"Livre\",\"cortes\":[1,2,3]}}",
        "{\"versao\":1,\"atual\":{\"nome\":\"\",\"formato\":\"Livre\",\"cortes\":[1,2,3],\"medidas\":[3,1,1,1,1]}}",
        "{\"versao\":1,\"atual\":{\"nome\":\"\",\"formato\":\"XX\",\"cortes\":[1]},\"chaves\":[1,{\"nome\":\"a\"},"
        "{\"nome\":\"nome longo demais\",\"formato\":\"KW1\",\"cortes\":[1,1,1,1,1]}]}"
    };
    for (const char* json : casos) {
        Sessao s(json);
        s.iniciar();
        TEST_ASSERT_TRUE_MESSAGE(naTela("Y2"), json);
        s.menu(4);
        TEST_ASSERT_TRUE_MESSAGE(naTela("< 0,0% >"), json);
        s.tecla("enter");
        s.menu(3);
        TEST_ASSERT_TRUE_MESSAGE(naTela("Nenhuma chave salva"), json);
    }
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(contas_da_chave);
    RUN_TEST(desenha_o_corte_em_tamanho_real);
    RUN_TEST(chave_longa_avanca_e_volta);
    RUN_TEST(todos_os_formatos_abrem);
    RUN_TEST(salva_abre_substitui_e_exclui);
    RUN_TEST(continua_de_onde_parou);
    RUN_TEST(vinte_chaves_cabem_no_limite);
    RUN_TEST(dados_estranhos_sao_ignorados);
    return UNITY_END();
}
