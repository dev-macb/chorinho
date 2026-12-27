#pragma once
#include <core/apps/Catalogo.h>

namespace TesteFormatos {
    using namespace Apps;

    inline std::string repetir(const char* texto, unsigned vezes) {
        std::string resultado;
        for (unsigned i = 0; i < vezes; ++i) resultado += texto;
        return resultado;
    }

    inline std::string manifesto(const std::string& id = "ventura", const std::string& nome = "Ventura",
                                 const std::string& versao = "1.0.0", const std::string& extra = "") {
        return "{\"api\":1,\"id\":\"" + id + "\",\"nome\":\"" + nome + "\",\"versao\":\"" + versao + "\"" + extra + "}";
    }

    inline void situacao(const std::string& texto, Situacao esperada, const std::string& pasta = "ventura") {
        Manifesto resultado;
        TEST_ASSERT_EQUAL_INT(int(esperada), int(lerManifesto(&texto, pasta, resultado)));
    }

    inline void manifesto_limites() {
        const auto id = std::string(24, 'a');
        const auto nome = repetir("á", 24);
        const auto descricao = repetir("ó", 120);
        auto texto = manifesto(id, nome, "12345678901.0.0", ",\"descricao\":\"" + descricao + "\"");
        texto.resize(limiteManifesto, ' ');
        Manifesto resultado;
        TEST_ASSERT_EQUAL_INT(int(Situacao::Valido), int(lerManifesto(&texto, id, resultado)));
        TEST_ASSERT_EQUAL_STRING(nome.c_str(), resultado.nome.c_str());
        TEST_ASSERT_EQUAL_STRING(descricao.c_str(), resultado.descricao.c_str());
        texto += ' ';
        situacao(texto, Situacao::ManifestoGrande);
        situacao(manifesto("a", "A"), Situacao::Valido, "a");
        situacao(manifesto("ventura", "\\uD83C\\uDFB2", "0.0.0", ",\"descricao\":\"\""), Situacao::Valido);
        situacao(manifesto(id + "a"), Situacao::ManifestoInvalido);
        situacao(manifesto("ventura", std::string(25, 'a')), Situacao::ManifestoInvalido);
        situacao(manifesto("ventura", repetir("🎲", 13)), Situacao::ManifestoInvalido);
        situacao(manifesto("ventura", "Ventura", "123456789012.0.0"), Situacao::ManifestoInvalido);
        situacao(manifesto("ventura", "Ventura", "1.0.0", ",\"descricao\":\"" + std::string(121, 'a') + "\""),
                 Situacao::ManifestoInvalido);
        situacao(manifesto("ventura", "Ventura", "1.0.0", ",\"descricao\":\"" + repetir("🎲", 61) + "\""),
                 Situacao::ManifestoInvalido);
    }

    inline void manifesto_formatos_invalidos() {
        for (const char* texto : {
                 R"({"id":"ventura","nome":"Ventura","versao":"1.0.0"})",
                 R"({"api":1,"nome":"Ventura","versao":"1.0.0"})",
                 R"({"api":1,"id":"ventura","versao":"1.0.0"})",
                 R"({"api":1,"id":"ventura","nome":"Ventura"})",
                 R"({"api":"1","id":"ventura","nome":"Ventura","versao":"1.0.0"})",
                 R"({"api":1,"id":1,"nome":"Ventura","versao":"1.0.0"})",
                 R"({"api":1,"id":"ventura","nome":true,"versao":"1.0.0"})",
                 R"({"api":1,"id":"ventura","nome":"Ventura","versao":1})",
                 R"({"api":1,"id":"ventura","nome":"Ventura","versao":"1.0.0","descricao":null})",
                 R"({"api":1,"id":"ventura","nome":"Ventura","versao":"1.0.0","extra":true})",
                 R"({"api":1,"api":1,"id":"ventura","nome":"Ventura","versao":"1.0.0"})",
                 "{api:1,id:'ventura',nome:'Ventura',versao:'1.0.0'}", "", "[]"}) {
            situacao(texto, Situacao::ManifestoInvalido);
        }
        for (const char* id : {"", "Ventura", "..", "v/x", "v\\/x", "-ventura", "ventura-", "a_b"})
            situacao(manifesto(id), Situacao::ManifestoInvalido);
        for (const char* nome : {"", "\\u0000", "\\n", "\\u0085", "\\uD800", "\\uDC00", "\xc0\xaf", "\xf4\x90\x80\x80"})
            situacao(manifesto("ventura", nome), Situacao::ManifestoInvalido);
        for (const char* versao : {"", "1.0", "1..0", "1.0.", "1.0.0.0", "1.0.0-beta", "-1.0.0"})
            situacao(manifesto("ventura", "Ventura", versao), Situacao::ManifestoInvalido);
        situacao(manifesto() + "{}", Situacao::ManifestoInvalido);
        situacao(manifesto() + '\0', Situacao::ManifestoInvalido);
        situacao(manifesto(), Situacao::IdDiferente, "Ventura");
        situacao(R"({"api":0})", Situacao::Incompativel);
        situacao(R"({"api":2,"campo-novo":[2]})", Situacao::Incompativel);
        situacao(R"({"api":1.0})", Situacao::ManifestoInvalido);
    }

    inline void config_padrao_e_serializacao() {
        ConfigApps config;
        const std::string original = R"({"versao":1,"som":false,"ordem":["ventura","outro","ventura"],"ocultos":["outro","outro"]})";
        TEST_ASSERT_EQUAL_INT(int(EstadoConfig::Valida), int(lerConfig(&original, config)));
        TEST_ASSERT_FALSE(config.som);
        TEST_ASSERT_EQUAL_UINT(2, config.ordem.size());
        TEST_ASSERT_EQUAL_UINT(1, config.ocultos.size());

        std::string gravado;
        TEST_ASSERT_TRUE(escreverConfig(config, gravado));
        ConfigApps recarregado;
        TEST_ASSERT_EQUAL_INT(int(EstadoConfig::Valida), int(lerConfig(&gravado, recarregado)));
        TEST_ASSERT_TRUE(config.ordem == recarregado.ordem && config.ocultos == recarregado.ocultos);
        TEST_ASSERT_FALSE(recarregado.som);
        TEST_ASSERT_EQUAL_INT(int(EstadoConfig::Ausente), int(lerConfig(nullptr, config)));
        TEST_ASSERT_TRUE(config.som && config.ordem.empty() && config.ocultos.empty());

        for (const std::string& invalido : {
                 std::string(), std::string(limiteConfig + 1, ' '),
                 std::string(R"({"versao":1,"som":0,"ordem":[],"ocultos":[]})"),
                 std::string(R"({"versao":2,"som":false,"ordem":[],"ocultos":[]})"),
                 std::string(R"({"versao":1,"som":false,"ordem":[],"extra":[]})"),
                 std::string(R"({"versao":1,"som":false,"ordem":["../x"],"ocultos":[]})"),
                 std::string(R"({"versao":1,"som":false,"ordem":null,"ocultos":[]})")}) {
            TEST_ASSERT_EQUAL_INT(int(EstadoConfig::Invalida), int(lerConfig(&invalido, recarregado)));
            TEST_ASSERT_TRUE(recarregado.som && recarregado.ordem.empty() && recarregado.ocultos.empty());
        }

        config.ordem.assign(limiteIds, "ventura");
        TEST_ASSERT_TRUE(escreverConfig(config, gravado));
        auto grande = std::string(R"({"versao":1,"som":true,"ocultos":[],"ordem":[)") +
                      repetir("\"ventura\",", limiteIds) + "\"ventura\"]}";
        TEST_ASSERT_EQUAL_INT(int(EstadoConfig::Invalida), int(lerConfig(&grande, config)));
        grande.erase(grande.find("\"ventura\","), sizeof("\"ventura\",") - 1);
        grande.resize(limiteConfig, ' ');
        TEST_ASSERT_EQUAL_INT(int(EstadoConfig::Valida), int(lerConfig(&grande, config)));
        config.ordem.assign(limiteIds + 1, "ventura");
        const auto anterior = gravado;
        TEST_ASSERT_FALSE(escreverConfig(config, gravado));
        TEST_ASSERT_EQUAL_STRING(anterior.c_str(), gravado.c_str());
    }

    inline void catalogo_situacoes_e_ordem() {
        Catalogo catalogo;
        const auto ventura = manifesto();
        const auto aviao = manifesto("aviao", "Ávião");
        const auto bola = manifesto("bola", "bola");
        const auto futuro = std::string(R"({"api":2})");
        const auto invalido = std::string("{");
        const auto grande = std::string(limiteManifesto + 1, ' ');

        catalogo.incluir("ventura", true, &ventura, true);
        catalogo.incluir("aviao", true, &aviao, true);
        catalogo.incluir("bola", true, &bola, true);
        catalogo.incluir(".oculto", true, &ventura, true);
        catalogo.incluir("solto", false, &ventura, true);
        catalogo.incluir("ventura", true, nullptr, false);
        catalogo.incluir("futuro", true, &futuro, false);
        catalogo.incluir("troca", true, &ventura, false);
        catalogo.incluir("ausente", true, nullptr, false);
        catalogo.incluir("invalido", true, &invalido, false);
        catalogo.incluir("grande", true, &grande, false);
        const auto semCodigo = manifesto("sem-codigo", "Sem código");
        catalogo.incluir("sem-codigo", true, &semCodigo, false);

        const auto& todos = catalogo.gerenciar();
        TEST_ASSERT_EQUAL_UINT(9, todos.size());
        auto conferir = [&](const char* pasta, Situacao esperada) {
            const auto app = std::find_if(todos.begin(), todos.end(), [&](const AppCatalogado& item) { return item.pasta == pasta; });
            TEST_ASSERT_TRUE(app != todos.end());
            TEST_ASSERT_EQUAL_INT(int(esperada), int(app->situacao));
        };
        conferir("futuro", Situacao::Incompativel);
        conferir("troca", Situacao::IdDiferente);
        conferir("ausente", Situacao::ManifestoAusente);
        conferir("invalido", Situacao::ManifestoInvalido);
        conferir("grande", Situacao::ManifestoGrande);
        conferir("sem-codigo", Situacao::CodigoAusente);

        ConfigApps config;
        const auto alfabetica = catalogo.instalados(config);
        TEST_ASSERT_EQUAL_UINT(3, alfabetica.size());
        TEST_ASSERT_EQUAL_STRING("aviao", todos[alfabetica[0]].pasta.c_str());
        TEST_ASSERT_EQUAL_STRING("bola", todos[alfabetica[1]].pasta.c_str());
        config.ordem = {"desinstalado", "ventura", "ventura", "bola"};
        config.ocultos = {"bola", "desinstalado"};
        const auto instalados = catalogo.instalados(config);
        TEST_ASSERT_EQUAL_UINT(2, instalados.size());
        TEST_ASSERT_EQUAL_STRING("ventura", todos[instalados[0]].pasta.c_str());
        TEST_ASSERT_EQUAL_STRING("aviao", todos[instalados[1]].pasta.c_str());
        for (const auto& app : todos) if (app.pasta == "bola") TEST_ASSERT_TRUE(Catalogo::oculto(app, config));
    }

    inline void catalogo_avisa_excesso() {
        Catalogo catalogo;
        for (size_t i = 0; i < limiteCatalogo; ++i) catalogo.incluir(std::to_string(i), true, nullptr, false);
        catalogo.incluir("0", true, nullptr, false);
        TEST_ASSERT_FALSE(catalogo.excedeu());
        catalogo.incluir("mais-um", true, nullptr, false);
        TEST_ASSERT_TRUE(catalogo.excedeu());
        TEST_ASSERT_EQUAL_UINT(limiteCatalogo, catalogo.gerenciar().size());
    }

    inline void visibilidade_respeita_ids_e_limite() {
        ConfigApps config;
        TEST_ASSERT_FALSE(alternarVisibilidade(config, "../ventura"));
        TEST_ASSERT_FALSE(alternarVisibilidade(config, "Ventura"));
        for (unsigned i = 0; i < limiteIds; ++i)
            TEST_ASSERT_TRUE(alternarVisibilidade(config, std::to_string(i)));
        TEST_ASSERT_FALSE(alternarVisibilidade(config, "ventura"));
        TEST_ASSERT_TRUE(alternarVisibilidade(config, "0"));
        TEST_ASSERT_TRUE(alternarVisibilidade(config, "ventura"));
        TEST_ASSERT_EQUAL_UINT(limiteIds, config.ocultos.size());
        std::string json;
        TEST_ASSERT_TRUE(escreverConfig(config, json));
        ConfigApps lida;
        TEST_ASSERT_EQUAL_INT(int(EstadoConfig::Valida), int(lerConfig(&json, lida)));
        TEST_ASSERT_TRUE(lida.ocultos == config.ocultos);
    }

    inline void remocao_esquece_o_app() {
        ConfigApps config;
        config.ordem = {"ventura", "ola"};
        config.ocultos = {"ola", "ventura"};
        TEST_ASSERT_TRUE(esquecerApp(config, "ventura"));
        TEST_ASSERT_TRUE(config.ordem == std::vector<std::string>{"ola"});
        TEST_ASSERT_TRUE(config.ocultos == std::vector<std::string>{"ola"});
        TEST_ASSERT_FALSE(esquecerApp(config, "ventura"));
    }
}
