#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>

struct lua_State;

namespace Apps {
    struct DadosSalvos;
    constexpr int larguraQuadro = 240, alturaQuadro = 114;
    constexpr size_t limiteModulo = 16 * 1024;

    struct CodigoLua {
        std::unique_ptr<char[]> texto;
        size_t tamanho = 0;
    };

    struct ApiLua {
        enum class Forma { Limpar, Texto, Linha, Retangulo, Circulo, Triangulo };
        struct Desenho {
            Forma forma;
            int x, y, a, b, c, d;
            uint16_t cor;
            bool cheio;
            const char* texto;
        };
        struct Cores { uint16_t fundo, texto, secundario, destaque, titulo, ativo, perigo; };

        Cores cores;
        void (*desenhar)(const Desenho&);
        int (*larguraTexto)(const char*, int);
        bool (*pressionada)(const char*);
        uint32_t (*agora)();
        const char* (*lerModulo)(const char*, CodigoLua&);
        void (*imprimir)(const char*, size_t);
        bool sair;
        bool carregando;
        unsigned modulos;
        void (*tocarTom)(unsigned, unsigned);
        void (*pararSom)();
        DadosSalvos* salvos;

        static void registrar(lua_State* L);
    };
}
