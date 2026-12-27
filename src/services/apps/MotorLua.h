#pragma once
#include <cstddef>
#include <cstdint>

struct lua_State;
struct lua_Debug;

namespace Apps {
    struct Limites {
        size_t memoria;
        uint32_t aberturaMs, chamadaMs;
    };

    // Executa um app com memória e tempo limitados. Não acessa hardware.
    class MotorLua {
    public:
        // Registra as funções oferecidas ao app. Roda protegida contra erros da Lua.
        using Registrar = void (*)(lua_State*);
        using Relogio = uint32_t (*)();

        explicit MotorLua(Limites valores) : limites(valores) {}
        ~MotorLua() { fechar(); }
        MotorLua(const MotorLua&) = delete;
        MotorLua& operator=(const MotorLua&) = delete;

        bool abrir(const char* codigo, size_t tamanho, const char* nome,
                   Relogio relogio, uint32_t semente, Registrar registrar = nullptr, void* contexto = nullptr);
        void fechar();
        bool aberto() const { return estado != nullptr; }
        bool iniciar();

        // Uma função que o app não definiu conta como sucesso.
        bool chamar(const char* funcao, bool obrigatoria = false);
        bool tecla(const char* nome, const char* caractere);
        bool atualizar(float dt, bool& desenhar);

        // Depois de um erro, o motor só pode ser fechado.
        const char* erro() const { return *mensagem ? mensagem : nullptr; }
        bool estourouTempo() const { return estourou; }
        size_t memoriaUsada() const { return usada; }
        size_t memoriaMaxima() const { return maxima; }

    private:
        struct Abertura;
        struct Chamada;

        Limites limites;
        lua_State* estado = nullptr;
        Relogio agora = nullptr;
        uint32_t inicio = 0, prazo = 0, inicioAbertura = 0;
        size_t usada = 0, maxima = 0;
        bool estourou = false;
        char mensagem[160] = {};

        static void* alocar(void* contexto, void* bloco, size_t antes, size_t depois);
        static int preparar(lua_State* L);
        static int executar(lua_State* L);
        static void vigiar(lua_State* L, lua_Debug* info);
        bool proteger(int (*funcao)(lua_State*), void* dados, uint32_t limite);
        bool chamar(Chamada& chamada);
    };
}
