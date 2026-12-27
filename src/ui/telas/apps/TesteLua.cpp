#ifdef CHORINHO_TESTE_LUA
#include "TesteLua.h"
#include "ScriptTeste.h"
#include "services/apps/MotorLua.h"
#include "services/audio/Som.h"
#include "services/conectividade/Conectividade.h"
#include "ui/componentes/Texto.h"
#include <M5Cardputer.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <lua.hpp>
#include <algorithm>

namespace TesteLua {
    enum class Fase { Fechada, Animacao, Erros, Ciclos, Resultado };
    static constexpr int altura = Layout::altura - Layout::conteudo;
    static constexpr uint32_t duracao = 15000;
    static constexpr unsigned ciclos = 50;

    static Fase fase;
    static M5Canvas quadro;
    static Apps::MotorLua motor(Apps::Limites{64 * 1024, 2000, 250});
    static uint32_t inicio, anterior;
    static unsigned passo;

    // Tempos em microssegundos.
    struct Etapa {
        uint64_t soma;
        uint32_t pico;
        void somar(uint32_t us) {
            soma += us;
            pico = std::max(pico, us);
        }
    };

    struct Medidas {
        bool ble;
        uint32_t livreAntes, blocoAntes, livreAberto, blocoAberto;
        uint32_t quadros, fps10, lua, pilhaLivre, pilhaAntes;
        Etapa logica, desenho, envio;
        unsigned errosContidos;
        uint32_t livrePrimeiro, livreUltimo, blocoUltimo;
        const char* falha;
    };
    static Medidas m;
    static char falha[160];

    static uint32_t relogio() { return millis(); }
    static uint32_t livre() { return heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); }
    static uint32_t bloco() { return heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); }
    static uint32_t pilha() { return uxTaskGetStackHighWaterMark(nullptr); }

    static int inteiro(lua_State* L, int i) { return int(luaL_checknumber(L, i)); }
    static uint16_t cor(lua_State* L, int i) { return uint16_t(luaL_optinteger(L, i, Tema::fundo)); }

    static int limpar(lua_State* L) {
        quadro.fillScreen(cor(L, 1));
        return 0;
    }

    static int retangulo(lua_State* L) {
        const int x = inteiro(L, 1), y = inteiro(L, 2), l = inteiro(L, 3), a = inteiro(L, 4);
        const int raio = int(luaL_optinteger(L, 7, 0));
        if (lua_toboolean(L, 6)) quadro.fillRoundRect(x, y, l, a, raio, cor(L, 5));
        else quadro.drawRoundRect(x, y, l, a, raio, cor(L, 5));
        return 0;
    }

    static int circulo(lua_State* L) {
        const int x = inteiro(L, 1), y = inteiro(L, 2), r = inteiro(L, 3);
        if (lua_toboolean(L, 5)) quadro.fillCircle(x, y, r, cor(L, 4));
        else quadro.drawCircle(x, y, r, cor(L, 4));
        return 0;
    }

    static int texto(lua_State* L) {
        const int x = inteiro(L, 1), y = inteiro(L, 2);
        const char* valor = luaL_checkstring(L, 3);
        quadro.setFont(&fonts::efontJA_12_b);
        quadro.setTextSize(float(luaL_optnumber(L, 5, 1)));
        quadro.setTextColor(cor(L, 4));
        const bool centro = !strcmp(luaL_optstring(L, 6, "esquerda"), "centro");
        quadro.drawString(valor, centro ? x - quadro.textWidth(valor) / 2 : x, y);
        return 0;
    }

    static int tom(lua_State* L) {
        Som::tocarTom(Som::Canal::Apps, inteiro(L, 1), inteiro(L, 2));
        return 0;
    }

    static void registrar(lua_State* L) {
        const luaL_Reg tela[] = {
            {"limpar", limpar}, {"retangulo", retangulo}, {"circulo", circulo}, {"texto", texto}, {nullptr, nullptr}
        };
        lua_newtable(L);
        luaL_setfuncs(L, tela, 0);
        lua_setglobal(L, "tela");
        const luaL_Reg som[] = {{"tom", tom}, {nullptr, nullptr}};
        lua_newtable(L);
        luaL_setfuncs(L, som, 0);
        lua_setglobal(L, "som");
        const struct { const char* nome; uint16_t valor; } cores[] = {
            {"fundo", Tema::fundo}, {"texto", Tema::texto}, {"secundario", Tema::secundario},
            {"destaque", Tema::destaque}, {"titulo", Tema::titulo}
        };
        lua_newtable(L);
        for (const auto& c : cores) {
            lua_pushinteger(L, c.valor);
            lua_setfield(L, -2, c.nome);
        }
        lua_setglobal(L, "cor");
    }

    static void liberar() {
        motor.fechar();
        quadro.deleteSprite();
    }

    static bool abrirApp() {
        // O quadro vem primeiro porque precisa do maior bloco contínuo.
        quadro.setPsram(false);
        quadro.setColorDepth(8);
        if (!quadro.createSprite(Layout::largura, altura)) {
            m.falha = "Sem memória para o quadro";
            return false;
        }
        if (motor.abrir(scriptDados, sizeof scriptDados - 1, "=principal.lua", relogio, esp_random(), registrar) &&
            motor.chamar("iniciar")) return true;
        snprintf(falha, sizeof falha, "%s", motor.erro());
        m.falha = falha;
        return false;
    }

    static bool animar(float dt) {
        bool desenhar = false;
        const uint32_t t0 = micros();
        bool ok = motor.atualizar(dt, desenhar);
        const uint32_t t1 = micros();
        ok = ok && motor.chamar("desenhar");
        const uint32_t t2 = micros();
        if (!ok) {
            snprintf(falha, sizeof falha, "%s", motor.erro());
            m.falha = falha;
            return false;
        }
        quadro.pushSprite(&M5Cardputer.Display, 0, Layout::conteudo);
        const uint32_t t3 = micros();
        m.logica.somar(t1 - t0);
        m.desenho.somar(t2 - t1);
        m.envio.somar(t3 - t2);
        ++m.quadros;
        return true;
    }

    static uint32_t media(const Etapa& etapa) { return m.quadros ? uint32_t(etapa.soma / m.quadros) : 0; }

    static bool fpsOk() { return m.fps10 >= 250; }
    static bool heapOk() { return m.livreAberto >= 60 * 1024; }
    static bool pilhaOk() { return m.pilhaLivre >= 2048; }
    static bool errosOk() { return m.errosContidos == totalCasos; }
    // Tolera pequenas alocações de outras tarefas durante a medição.
    static bool ciclosOk() { return m.livreUltimo + 1024 >= m.livrePrimeiro; }

    static void relatar() {
        Serial.printf("LUA,ble,%d\n", m.ble);
        if (m.falha) Serial.printf("LUA,falha,%s\n", m.falha);
        Serial.printf("LUA,heap_antes,%u,maior_bloco,%u\n", unsigned(m.livreAntes), unsigned(m.blocoAntes));
        Serial.printf("LUA,heap_aberto,%u,maior_bloco,%u,ok,%d\n",
                      unsigned(m.livreAberto), unsigned(m.blocoAberto), heapOk());
        Serial.printf("LUA,memoria_lua,%u\n", unsigned(m.lua));
        Serial.printf("LUA,quadros,%u,fps_x10,%u,ok,%d\n", unsigned(m.quadros), unsigned(m.fps10), fpsOk());
        Serial.printf("LUA,logica_us,%u,pico,%u\n", unsigned(media(m.logica)), unsigned(m.logica.pico));
        Serial.printf("LUA,desenho_us,%u,pico,%u\n", unsigned(media(m.desenho)), unsigned(m.desenho.pico));
        Serial.printf("LUA,envio_us,%u,pico,%u\n", unsigned(media(m.envio)), unsigned(m.envio.pico));
        Serial.printf("LUA,pilha_total,%u,livre_antes,%u,livre,%u,ok,%d\n", unsigned(getArduinoLoopTaskStackSize()),
                      unsigned(m.pilhaAntes), unsigned(m.pilhaLivre), pilhaOk());
        Serial.printf("LUA,erros_contidos,%u,de,%u,ok,%d\n", m.errosContidos, totalCasos, errosOk());
        Serial.printf("LUA,ciclos,%u,heap_primeiro,%u,heap_ultimo,%u,maior_bloco,%u,ok,%d\n", ciclos,
                      unsigned(m.livrePrimeiro), unsigned(m.livreUltimo), unsigned(m.blocoUltimo), ciclosOk());
    }

    static bool concluir() {
        liberar();
        Som::parar(Som::Canal::Apps);
        m.pilhaLivre = pilha();
        fase = Fase::Resultado;
        relatar();
        return true;
    }

    bool aberto() { return fase != Fase::Fechada; }

    void abrir() {
        m = Medidas{};
        m.ble = Conectividade::ativo(Conectividade::Radio::Ble);
        m.livreAntes = livre();
        m.blocoAntes = bloco();
        m.pilhaAntes = pilha();
        Som::iniciar();
        fase = Fase::Animacao;
        if (!abrirApp()) {
            concluir();
            return;
        }
        m.livreAberto = livre();
        m.blocoAberto = bloco();
        inicio = anterior = millis();
    }

    static bool atualizarAnimacao() {
        const uint32_t agora = millis();
        const float dt = std::min<uint32_t>(agora - anterior, 100) / 1000.0f;
        anterior = agora;
        if (!animar(dt)) return concluir();
        m.livreAberto = std::min(m.livreAberto, livre());
        m.blocoAberto = std::min(m.blocoAberto, bloco());
        const uint32_t tempo = millis() - inicio;
        if (tempo < duracao) return false;
        m.fps10 = uint32_t(uint64_t(m.quadros) * 10000 / tempo);
        m.lua = motor.memoriaMaxima();
        liberar();
        passo = 0;
        fase = Fase::Erros;
        return true;
    }

    static bool atualizarErros() {
        const auto& caso = casos[passo];
        const uint32_t antes = millis();
        const bool terminou = motor.abrir(caso.codigo, strlen(caso.codigo), "=principal.lua", relogio, 1);
        const uint32_t tempo = millis() - antes;
        const bool contido = !terminou && motor.erro();
        Serial.printf("LUA,erro,%s,contido,%d,ms,%u,pilha_livre,%u,%s\n", caso.nome, contido,
                      unsigned(tempo), unsigned(pilha()), motor.erro() ? motor.erro() : "sem erro");
        motor.fechar();
        m.errosContidos += contido;
        if (++passo == totalCasos) {
            passo = 0;
            fase = Fase::Ciclos;
        }
        return true;
    }

    static bool atualizarCiclos() {
        // Estes quadros não podem alterar as médias da animação.
        const Medidas medidas = m;
        const bool ok = abrirApp() && animar(0.033f) && animar(0.033f);
        const char* motivo = m.falha;
        m = medidas;
        m.falha = motivo;
        liberar();
        if (!ok) return concluir();
        m.livreUltimo = livre();
        m.blocoUltimo = bloco();
        if (!passo) m.livrePrimeiro = m.livreUltimo;
        return ++passo == ciclos && concluir();
    }

    bool atualizar(bool visivel) {
        if (!visivel) return false;
        switch (fase) {
            case Fase::Animacao: return atualizarAnimacao();
            case Fase::Erros: return atualizarErros();
            case Fase::Ciclos: return atualizarCiclos();
            default: return false;
        }
    }

    bool tratar(Menu::Acao acao) {
        if (acao == Menu::Acao::Voltar) {
            liberar();
            Som::parar(Som::Canal::Apps);
            fase = Fase::Fechada;
            return true;
        }
        if (acao != Menu::Acao::Confirmar || fase != Fase::Resultado) return false;
        abrir();
        return true;
    }

    static void linha(int i, const char* nome, bool ok, const char* valor) {
        auto& tela = M5Cardputer.Display;
        const int y = Layout::conteudo + 1 + i * 14;
        Menu::fonte();
        tela.setTextColor(Tema::texto);
        tela.drawString(nome, Layout::margem, y);
        tela.setTextColor(ok ? Tema::ativo : Tema::perigo);
        tela.drawString(valor, Layout::largura - Layout::margem - tela.textWidth(valor), y);
    }

    void desenhar() {
        char valor[48];
        snprintf(valor, sizeof valor, "Teste da Lua%s", m.ble ? " + Bluetooth" : "");
        Menu::cabecalho(valor);
        if (fase == Fase::Erros) {
            snprintf(valor, sizeof valor, "Erro forçado %u de %u", passo + 1, totalCasos);
            Menu::centralizar(valor, 49, Tema::texto);
            Menu::centralizar(casos[passo].nome, 72, Tema::secundario);
            return;
        }
        if (fase == Fase::Ciclos) return Menu::centralizar("Abrindo e fechando 50 vezes", 49, Tema::texto);
        if (fase != Fase::Resultado) return;
        if (m.falha) {
            Menu::centralizar("O teste parou", 49, Tema::perigo);
            Menu::centralizar(m.falha, 72, Tema::secundario);
            return Menu::dica("Enter: repetir   Esc: sair");
        }
        snprintf(valor, sizeof valor, "%u.%u", unsigned(m.fps10 / 10), unsigned(m.fps10 % 10));
        linha(0, "Quadros/s (25)", fpsOk(), valor);
        snprintf(valor, sizeof valor, "%u / %u KiB", unsigned(m.livreAberto / 1024), unsigned(m.blocoAberto / 1024));
        linha(1, "Heap / bloco (60)", heapOk(), valor);
        snprintf(valor, sizeof valor, "%u B", unsigned(m.lua));
        linha(2, "Memória da Lua", true, valor);
        snprintf(valor, sizeof valor, "%u de %u B", unsigned(m.pilhaLivre), unsigned(getArduinoLoopTaskStackSize()));
        linha(3, "Pilha livre (2048)", pilhaOk(), valor);
        snprintf(valor, sizeof valor, "%u de %u", m.errosContidos, totalCasos);
        linha(4, "Erros contidos", errosOk(), valor);
        snprintf(valor, sizeof valor, "%d B", int(m.livreUltimo) - int(m.livrePrimeiro));
        linha(5, "Heap em 50 ciclos", ciclosOk(), valor);
        Menu::dica("Enter: repetir   Esc: sair");
    }
}
#endif
