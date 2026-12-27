#pragma once
#include <services/apps/ApiLua.h>
#include <services/apps/SalvosLua.h>
#include <services/armazenamento/ArquivoSeguro.h>
#include <filesystem>

namespace TesteApiLua {
    using Apps::ApiLua;
    static unsigned desenhos, leituras, tons, paradas;
    static Apps::DadosSalvos dados;
    static ApiLua::Desenho ultimo;

    inline void desenhar(const ApiLua::Desenho& d) { ultimo = d; ++desenhos; }
    inline int largura(const char* texto, int tamanho) { return int(strlen(texto)) * tamanho * 6; }
    inline bool pressionada(const char* nome) { return !strcmp(nome, "enter"); }
    inline uint32_t tempo() { return 123; }
    inline void imprimir(const char*, size_t) {}
    inline void tocarTom(unsigned hz, unsigned ms) {
        TEST_ASSERT_EQUAL_UINT(880, hz);
        TEST_ASSERT_EQUAL_UINT(60, ms);
        ++tons;
    }
    inline void pararSom() { ++paradas; }

    inline const char* ler(const char* nome, Apps::CodigoLua& codigo) {
        ++leituras;
        const char* modulo = "return {valor = 6}";
        if (!strcmp(nome, "ciclo")) modulo = "return require('ciclo')";
        if (!strcmp(nome, "binario")) modulo = "\x1bLua";
        if (!strcmp(nome, "falha")) modulo = "error('falha do módulo')";
        codigo.tamanho = strlen(modulo);
        codigo.texto.reset(new char[codigo.tamanho]);
        memcpy(codigo.texto.get(), modulo, codigo.tamanho);
        return nullptr;
    }

    inline ApiLua novaApi() {
        desenhos = leituras = tons = paradas = 0;
        dados = Apps::DadosSalvos{};
        return {{1, 2, 3, 4, 5, 6, 7}, desenhar, largura, pressionada, tempo, ler, imprimir,
                false, true, 0, tocarTom, pararSom, &dados};
    }

    inline bool abrir(Apps::MotorLua& motor, ApiLua& api, const char* script) {
        return motor.abrir(script, strlen(script), "@principal.lua", relogio, 7, ApiLua::registrar, &api);
    }

    inline void callbacks_e_desenho() {
        auto api = novaApi();
        Apps::MotorLua motor(limites);
        TEST_ASSERT_TRUE(abrir(motor, api, R"lua(
            assert(tela.largura == 240 and tela.altura == 114 and app.api == 1)
            assert(cor.rgb(255, 255, 255) == 65535 and cor.fundo == 1)
            function iniciar() valor = 1 end
            function tecla(nome, caractere)
                assert(nome == 'enter' and caractere == '')
                assert(teclado.pressionada('enter') and not teclado.pressionada('espaco'))
                valor = 5
            end
            function atualizar(dt) assert(dt > 0 and dt <= 0.1); return true end
            function desenhar()
                assert(valor == 5 and tempo.agora() == 123)
                tela.limpar()
                tela.linha(-10, 0, 239, 113)
                tela.retangulo(0, 0, 12, 12, cor.ativo, true, 2)
                tela.circulo(10, 10, 3)
                tela.triangulo(4, 4, 9, 4, 6, 9)
                tela.bitmap(10, 10, {'#.', '.#'}, cor.perigo, 2)
                assert(tela.larguraTexto('a', 3) == 18)
                tela.texto(120, 10, valor, cor.destaque, 2, 'centro')
            end
            function encerrar() app.sair() end
        )lua"));
        TEST_ASSERT_TRUE_MESSAGE(motor.iniciar(), motor.erro());
        TEST_ASSERT_TRUE_MESSAGE(motor.tecla("enter", ""), motor.erro());
        bool pediu;
        TEST_ASSERT_TRUE(motor.atualizar(0.034f, pediu));
        TEST_ASSERT_TRUE(pediu);
        TEST_ASSERT_TRUE_MESSAGE(motor.chamar("desenhar", true), motor.erro());
        TEST_ASSERT_EQUAL_UINT(8, desenhos);
        TEST_ASSERT_EQUAL_INT(114, ultimo.x);
        TEST_ASSERT_EQUAL_INT(4, ultimo.cor);
        TEST_ASSERT_TRUE(motor.chamar("encerrar"));
        TEST_ASSERT_TRUE(api.sair);
        motor.fechar();
        TEST_ASSERT_EQUAL_UINT(0, motor.memoriaUsada());
    }

    inline void require_cache_e_erros() {
        auto api = novaApi();
        Apps::MotorLua motor(limites);
        TEST_ASSERT_TRUE(abrir(motor, api, R"lua(
            local modulo = require('dado')
            assert(modulo.valor == 6 and require('dado') == modulo)
            assert(not pcall(require, 'ciclo'))
            assert(not pcall(require, 'falha'))
            function desenhar()
                assert(require('dado') == modulo and not pcall(require, 'novo'))
            end
        )lua"));
        TEST_ASSERT_EQUAL_UINT(3, leituras);
        TEST_ASSERT_EQUAL_UINT(1, api.modulos);
        api.carregando = false;
        TEST_ASSERT_TRUE_MESSAGE(motor.chamar("desenhar", true), motor.erro());
        TEST_ASSERT_EQUAL_UINT(3, leituras);
        api = novaApi();
        TEST_ASSERT_FALSE(abrir(motor, api, "require('../dado')"));
        TEST_ASSERT_EQUAL_UINT(0, leituras);
        TEST_ASSERT_FALSE(abrir(motor, api, "require('binario')"));
        TEST_ASSERT_NOT_NULL(strstr(motor.erro(), "binary chunk"));
        TEST_ASSERT_TRUE(abrir(motor, api, "assert(require('dado').valor == 6)"));
        TEST_ASSERT_EQUAL_UINT(2, leituras);
        TEST_ASSERT_FALSE(motor.chamar("desenhar", true));
        TEST_ASSERT_NOT_NULL(strstr(motor.erro(), "desenhar"));
    }

    inline void argumentos_invalidos() {
        auto api = novaApi();
        Apps::MotorLua motor(limites);
        for (const char* script : {
                 "tela.linha(0/0,0,10,10)", "tela.circulo(0,0,-1)", "tela.limpar('15')",
                 "tela.texto(0,0,'x',1,5)", "tela.texto(0,0,'x',1,1,'meio')",
                 "tela.retangulo(0,0,10,10,1,'sim',2)", "tela.bitmap(0,0,{42})", "cor.rgb(0,256,0)",
                 "teclado.pressionada({})", "table.move({}, 1, 4097, 1)", "string.rep('',32769)"}) {
            TEST_ASSERT_FALSE_MESSAGE(abrir(motor, api, script), script);
            TEST_ASSERT_NOT_NULL(motor.erro());
        }
    }

    inline void som_e_dados_entre_sessoes() {
        auto api = novaApi();
        Apps::MotorLua motor(limites);
        TEST_ASSERT_TRUE_MESSAGE(abrir(motor, api, R"lua(
            assert(next(salvos.ler()) == nil)
            som.tom(880, 60)
            som.parar()
            assert(not pcall(som.tom, 99, 1) and not pcall(som.tom, 100, 1001))
            assert(salvos.gravar({recorde = 1}))
            assert(salvos.gravar({recorde = 18, dado = {6, 5, 4}, opcoes = {som = false, f = 1.25, s = 'ação\n"'}}))
            local estado = salvos.ler(); estado.recorde = 0
            assert(salvos.ler().recorde == 18)
        )lua"), motor.erro());
        TEST_ASSERT_EQUAL_UINT(1, tons);
        TEST_ASSERT_EQUAL_UINT(1, paradas);
        TEST_ASSERT_TRUE(dados.pendente);
        motor.fechar();
        TEST_ASSERT_TRUE_MESSAGE(abrir(motor, api, R"lua(
            function iniciar()
                local t = salvos.ler()
                assert(t.recorde == 18 and t.dado[1] == 6 and t.dado[3] == 4 and #t.dado == 3)
                assert(t.opcoes.som == false and t.opcoes.f == 1.25 and t.opcoes.s == 'ação\n"')
            end
        )lua"), motor.erro());
        TEST_ASSERT_TRUE_MESSAGE(motor.iniciar(), motor.erro());
        for (const char* json : {"{", "{}lixo", "[1,null]", "{\"x\":[[[[]]]]}"}) {
            dados.json = json;
            TEST_ASSERT_TRUE(abrir(motor, api, "assert(next(salvos.ler()) == nil)"));
        }
    }

    inline void salvos_recusa_formatos_invalidos() {
        auto api = novaApi();
        Apps::MotorLua motor(limites);
        TEST_ASSERT_TRUE_MESSAGE(abrir(motor, api, R"lua(
            assert(salvos.gravar({x = string.rep('x', 4088)}))
            local ciclo = {}; ciclo[1] = ciclo
            for _, v in ipairs({ciclo, {{{{{5}}}}}, {x = function() end}, {x = 0/0},
                                {[1] = 1, [3] = 3}, {[2] = 1, a = 2}, {x = string.rep('x', 4089)}}) do
              local ok, motivo = salvos.gravar(v)
              assert(ok == false and type(motivo) == 'string')
            end
            assert(#salvos.ler().x == 4088)
        )lua"), motor.erro());
        TEST_ASSERT_EQUAL_UINT(Apps::limiteSalvos, dados.json.size());
    }

    inline void recupera_backup_da_gravacao() {
        namespace fs = std::filesystem;
        using L = ArquivoSeguro::Leitura;
        const auto identificador = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto pasta = fs::temp_directory_path() / ("chorinho-salvos-" + std::to_string(identificador));
        TEST_ASSERT_TRUE(fs::create_directory(pasta));
        const std::string base = (pasta / "estado").string();
        const auto presente = [] { return true; };
        std::string texto;
        TEST_ASSERT_EQUAL_INT(int(L::Ausente), int(ArquivoSeguro::ler(base, 4096, texto)));
        TEST_ASSERT_TRUE(ArquivoSeguro::gravar(base, "{\"n\":1}", presente));
        TEST_ASSERT_FALSE(ArquivoSeguro::gravar(base, "{\"n\":2}", [] { return false; }));
        TEST_ASSERT_TRUE(fs::exists(base + ".tmp"));
        fs::rename(base + ".json", base + ".bak");
        TEST_ASSERT_EQUAL_INT(int(L::Lido), int(ArquivoSeguro::ler(base, 4096, texto)));
        TEST_ASSERT_EQUAL_STRING("{\"n\":1}", texto.c_str());
        TEST_ASSERT_TRUE(ArquivoSeguro::gravar(base, "{\"n\":3}", presente));
        TEST_ASSERT_FALSE(fs::exists(base + ".bak") || fs::exists(base + ".tmp"));
        TEST_ASSERT_EQUAL_INT(int(L::Lido), int(ArquivoSeguro::ler(base, 4096, texto)));
        TEST_ASSERT_EQUAL_STRING("{\"n\":3}", texto.c_str());
        TEST_ASSERT_EQUAL_INT(int(L::Grande), int(ArquivoSeguro::ler(base, 3, texto)));
        fs::remove(base + ".json");
        TEST_ASSERT_TRUE(fs::remove(pasta));
    }

    inline void apaga_dados_e_copias() {
        namespace fs = std::filesystem;
        using E = ArquivoSeguro::Exclusao;
        const auto identificador = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto pasta = fs::temp_directory_path() / ("chorinho-apagar-" + std::to_string(identificador));
        TEST_ASSERT_TRUE(fs::create_directory(pasta));
        const std::string base = (pasta / "estado").string();
        const auto presente = [] { return true; };
        TEST_ASSERT_EQUAL_INT(int(E::Ausente), int(ArquivoSeguro::apagar(base)));
        TEST_ASSERT_TRUE(ArquivoSeguro::gravar(base, "{}", presente));
        TEST_ASSERT_TRUE(ArquivoSeguro::gravar(base + "2", "{}", presente));
        fs::copy_file(base + ".json", base + ".bak");
        fs::copy_file(base + ".json", base + ".tmp");
        TEST_ASSERT_EQUAL_INT(int(E::Apagado), int(ArquivoSeguro::apagar(base)));
        std::string texto;
        TEST_ASSERT_EQUAL_INT(int(ArquivoSeguro::Leitura::Ausente), int(ArquivoSeguro::ler(base, 4096, texto)));
        TEST_ASSERT_FALSE(fs::exists(base + ".tmp"));
        TEST_ASSERT_TRUE(fs::exists(base + "2.json"));
        fs::create_directory(base + ".json");
        TEST_ASSERT_EQUAL_INT(int(E::Erro), int(ArquivoSeguro::apagar(base)));
        fs::remove(base + ".json");
        fs::remove(base + "2.json");
        TEST_ASSERT_TRUE(fs::remove(pasta));
    }

    inline void leitura_distingue_as_falhas() {
        namespace fs = std::filesystem;
        using L = ArquivoSeguro::Leitura;
        const auto identificador = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto pasta = fs::temp_directory_path() / ("chorinho-leitura-" + std::to_string(identificador));
        TEST_ASSERT_TRUE(fs::create_directory(pasta));
        const std::string base = (pasta / "config").string(), arquivo = base + ".json";
        std::string texto = "anterior";
        TEST_ASSERT_EQUAL_INT(int(L::Ausente), int(ArquivoSeguro::lerArquivo(arquivo, 4, texto)));
        TEST_ASSERT_TRUE(texto.empty());
        TEST_ASSERT_TRUE(ArquivoSeguro::gravar(base, "12345", [] { return true; }));
        TEST_ASSERT_EQUAL_INT(int(L::Lido), int(ArquivoSeguro::lerArquivo(arquivo, 5, texto)));
        TEST_ASSERT_EQUAL_STRING("12345", texto.c_str());
        // O catálogo reconhece um manifesto grande pelo byte excedente.
        TEST_ASSERT_EQUAL_INT(int(L::Grande), int(ArquivoSeguro::lerArquivo(arquivo, 3, texto)));
        TEST_ASSERT_EQUAL_UINT(4, texto.size());
        TEST_ASSERT_EQUAL_INT(int(L::Grande), int(ArquivoSeguro::ler(base, 3, texto)));
        TEST_ASSERT_TRUE(texto.empty());
        fs::remove(arquivo);
        TEST_ASSERT_TRUE(fs::create_directory(arquivo));
        TEST_ASSERT_EQUAL_INT(int(L::Invalido), int(ArquivoSeguro::lerArquivo(arquivo, 5, texto)));
        TEST_ASSERT_TRUE(texto.empty());
        fs::remove(arquivo);
        TEST_ASSERT_TRUE(fs::remove(pasta));
    }
}
