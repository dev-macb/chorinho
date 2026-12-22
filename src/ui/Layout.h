#pragma once

namespace Layout {
    constexpr int largura = 240, altura = 135;
    constexpr int centro = largura / 2;
    constexpr int margem = 8, espaco = 6;
    constexpr int util = largura - 2 * margem;
    constexpr int cabecalho = 20, conteudo = cabecalho + 1;
    constexpr int raio = 3;
    constexpr int barra = 200, inicioBarra = (largura - barra) / 2;

    namespace Confirmacao {
        constexpr int topo = 75, altura = 27;
        constexpr int largura = (util - margem) / 2;
        constexpr int esquerda = margem, direita = Layout::largura - margem - largura;
    }

    namespace Grade {
        constexpr int largura = (Layout::largura - 2 * espaco - 4) / 2;
        constexpr int altura = 31;
        constexpr int x(unsigned item) { return espaco + (largura + 4) * (item % 2); }
        constexpr int y(unsigned item) { return conteudo + 2 + (altura + 2) * (item / 2); }
    }

    namespace Previa {
        constexpr int topo = conteudo + 2, altura = 96, linha = 14;
    }

    namespace Campo {
        constexpr int altura = 29;
    }

    namespace Lista {
        constexpr unsigned visiveis = 4;
        constexpr int topo = conteudo + 2, altura = 22, passo = altura + 2;
        constexpr int largura = util - espaco;
        constexpr int icone = margem + 7, texto = icone + 16 + margem;
        constexpr int direita = margem + largura - margem;
        constexpr int trilho = margem + largura + 4;
        constexpr int comprimento = passo * (visiveis - 1) + altura;
        constexpr int y(unsigned linha) { return topo + passo * linha; }
    }

    namespace Fonte {
        constexpr float normal = 1.0f, titulo = 1.25f, destaque = 1.5f;
        constexpr float valor = 1.75f, grande = 2.0f;
        constexpr int alturaDestaque = int(12 * destaque);
    }
}

namespace Menu {
    constexpr int alturaCabecalho = Layout::cabecalho;
    constexpr int inicioConteudo = Layout::conteudo;
    constexpr unsigned linhasVisiveis = Layout::Lista::visiveis;

    constexpr unsigned inicioLista(unsigned atual) {
        return atual < linhasVisiveis ? 0 : atual - (linhasVisiveis - 1);
    }

    // Índices relativos à janela visível. A construção padrão redesenha a lista inteira.
    struct Linhas {
        unsigned anterior, atual;
        constexpr Linhas() : anterior(linhasVisiveis), atual(linhasVisiveis) {}
        constexpr Linhas(unsigned antes, unsigned depois) : anterior(antes), atual(depois) {}
        static constexpr Linhas mudanca(unsigned antes, unsigned depois) {
            return inicioLista(antes) != inicioLista(depois) ? Linhas() :
                   Linhas(antes - inicioLista(antes), depois - inicioLista(depois));
        }

        constexpr bool completa() const { return anterior == linhasVisiveis; }
        constexpr bool inclui(unsigned i) const { return completa() || i == anterior || i == atual; }
    };
}
