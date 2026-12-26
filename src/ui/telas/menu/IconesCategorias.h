#pragma once

#include <core/interface/MenuPrincipal.h>
#include <initializer_list>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Ícones animados das categorias, em contorno. As coordenadas partem do centro do ícone e
// vão de -16 a 16: na escala 2 (seleção) ocupam 64 px e na escala 1 (vizinhas), 32 px.
namespace Menu {
    struct Ponto { float x, y; };
    enum class CorIcone : uint8_t { Fundo, Traco, Detalhe };

    // Quadro de dois bits por ponto. A largura é a distância entre dois ícones do carrossel.
    class QuadroIcone {
    public:
        static constexpr int largura = 86, altura = 66;

        void limpar() { memset(mapa, 0, sizeof mapa); }
        CorIcone em(int x, int y) const { return CorIcone(mapa[y][x / 4] >> (x % 4 * 2) & 3); }
        void ponto(int x, int y, CorIcone cor) {
            if (unsigned(x) >= unsigned(largura) || unsigned(y) >= unsigned(altura)) return;
            uint8_t& grupo = mapa[y][x / 4];
            const int desloca = x % 4 * 2;
            grupo = uint8_t((grupo & ~(3 << desloca)) | (int(cor) << desloca));
        }

    private:
        uint8_t mapa[altura][(largura + 3) / 4];
    };

    class Pincel {
        struct Pixel { int x, y; };
        QuadroIcone& quadro;
        float escala;
        int pena;

        // Meio ponto sobe sempre no mesmo sentido, para partes iguais terem o mesmo tamanho.
        Pixel pixel(Ponto p) const {
            return {QuadroIcone::largura / 2 + int(floorf(p.x * escala + 0.5f)),
                    QuadroIcone::altura / 2 + int(floorf(p.y * escala + 0.5f))};
        }

    public:
        Pincel(QuadroIcone& alvo, float ampliacao)
            : quadro(alvo), escala(ampliacao), pena(ampliacao < 1.5f ? 1 : 2) {}

        void linha(Ponto a, Ponto b, CorIcone cor) {
            Pixel p = pixel(a);
            const Pixel fim = pixel(b);
            const int dx = abs(fim.x - p.x), dy = -abs(fim.y - p.y);
            int erro = dx + dy;
            while (true) {
                for (int j = 0; j < pena; ++j)
                    for (int i = 0; i < pena; ++i) quadro.ponto(p.x - i, p.y - j, cor);
                if (p.x == fim.x && p.y == fim.y) return;
                const int dobro = 2 * erro;
                if (dobro >= dy) { erro += dy; p.x += p.x < fim.x ? 1 : -1; }
                if (dobro <= dx) { erro += dx; p.y += p.y < fim.y ? 1 : -1; }
            }
        }

        // Liga em um contorno fechado os n pontos devolvidos pela função.
        template<class Vertice>
        void contorno(unsigned n, Vertice vertice, CorIcone cor) {
            const Ponto primeiro = vertice(0);
            Ponto anterior = primeiro;
            for (unsigned i = 1; i < n; ++i) {
                const Ponto atual = vertice(i);
                linha(anterior, atual, cor);
                anterior = atual;
            }
            linha(anterior, primeiro, cor);
        }

        template<size_t N>
        void contorno(const Ponto (&pontos)[N], CorIcone cor) {
            contorno(N, [&](unsigned i) -> Ponto { return pontos[i]; }, cor);
        }

        // Preenche um quadrilátero convexo.
        void preencher(const Ponto (&pontos)[4], CorIcone cor) {
            Pixel p[4];
            int topo = QuadroIcone::altura, base = 0;
            for (int i = 0; i < 4; ++i) {
                p[i] = pixel(pontos[i]);
                if (p[i].y < topo) topo = p[i].y;
                if (p[i].y > base) base = p[i].y;
            }
            for (int y = topo; y < base; ++y) {
                float esquerda = QuadroIcone::largura, direita = -1;
                for (int i = 0; i < 4; ++i) {
                    const Pixel a = p[i], b = p[(i + 1) % 4];
                    if ((a.y <= y) == (b.y <= y)) continue;
                    const float x = a.x + float(y - a.y) * (b.x - a.x) / (b.y - a.y);
                    esquerda = fminf(esquerda, x);
                    direita = fmaxf(direita, x);
                }
                for (int x = lroundf(esquerda); x <= lroundf(direita); ++x) quadro.ponto(x, y, cor);
            }
        }

        void quadrado(Ponto centro, float metade, CorIcone cor) {
            const Ponto cantos[] = {{centro.x - metade, centro.y - metade}, {centro.x + metade, centro.y - metade},
                                    {centro.x + metade, centro.y + metade}, {centro.x - metade, centro.y + metade}};
            contorno(cantos, cor);
        }

        void bloco(Ponto centro, float metade, CorIcone cor) {
            const Ponto cantos[] = {{centro.x - metade, centro.y - metade}, {centro.x + metade, centro.y - metade},
                                    {centro.x + metade, centro.y + metade}, {centro.x - metade, centro.y + metade}};
            preencher(cantos, cor);
        }

        void quadradoChanfrado(Ponto centro, float m, float canto, CorIcone cor) {
            const float x = centro.x, y = centro.y, c = m - canto;
            const Ponto pontos[] = {{x - c, y - m}, {x + c, y - m}, {x + m, y - c}, {x + m, y + c},
                                    {x + c, y + m}, {x - c, y + m}, {x - m, y + c}, {x - m, y - c}};
            contorno(pontos, cor);
        }
    };

    // Cada desenho recebe a fase do ciclo (0 a 1) e a força da animação (0 em repouso).
    namespace DesenhoCategoria {
        constexpr float pi = 3.14159265f;

        inline float limitar(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
        inline float suave(float v) { v = limitar(v); return v * v * (3 - 2 * v); }
        // Sobe de a até b, permanece em 1 e desce de c até d.
        inline float pulso(float v, float a, float b, float c, float d) {
            return suave((v - a) / (b - a)) * (1 - suave((v - c) / (d - c)));
        }

        // Os blocos acendem em sequência.
        inline void apps(Pincel& p, float fase, float forca) {
            static const Ponto centros[] = {{-7.5f, -7.5f}, {7.5f, -7.5f}, {7.5f, 7.5f}, {-7.5f, 7.5f}};
            for (int i = 0; i < 4; ++i) {
                const float inicio = 0.2f * i;
                const float k = forca * pulso(fase, inicio, inicio + 0.12f, inicio + 0.2f, inicio + 0.36f);
                p.quadradoChanfrado(centros[i], 5 + k, 1.5f, CorIcone::Traco);
                if (k > 0.1f) p.bloco(centros[i], 2.6f * k, CorIcone::Traco);
            }
        }

        // O sinal entra pelos lados, acende o núcleo e sai por cima e por baixo.
        inline void modulos(Pincel& p, float fase, float forca) {
            const float entra = limitar(fase / 0.35f), sai = limitar((fase - 0.6f) / 0.35f);
            for (int lado : {-1, 1}) {
                for (int n : {-5, 0, 5}) {
                    const float y = float(n);
                    p.linha({lado * 10.0f, y}, {lado * 14.0f, y}, CorIcone::Detalhe);
                    p.linha({y, lado * 10.0f}, {y, lado * 14.0f}, CorIcone::Detalhe);
                    if (forca < 0.5f) continue;
                    if (entra > 0 && entra < 1) {
                        const float d = 14 - 4 * entra;
                        p.linha({lado * d, y}, {lado * fmaxf(10, d - 2), y}, CorIcone::Traco);
                    }
                    if (sai > 0 && sai < 1) {
                        const float d = 10 + 4 * sai;
                        p.linha({y, lado * d}, {y, lado * fmaxf(10, d - 2)}, CorIcone::Traco);
                    }
                }
            }
            p.quadradoChanfrado({0, 0}, 9.5f, 1, CorIcone::Traco);
            p.quadrado({0, 0}, 4.5f, CorIcone::Traco);
            const float k = forca * pulso(fase, 0.32f, 0.44f, 0.52f, 0.66f);
            if (k > 0.1f) p.bloco({0, 0}, 2.6f * k, CorIcone::Traco);
        }

        // A chave aperta a porca, volta e aperta de novo.
        inline void ferramentas(Pincel& p, float fase, float forca) {
            static const Ponto cabo[] = {{-2.7f, 19}, {-1.2f, 20.5f}, {1.2f, 20.5f}, {2.7f, 19}};
            static const Ponto boca[] = {{2.9f, 1}, {1.4f, 2.9f}, {-1.4f, 2.9f}, {-2.9f, 1}};
            constexpr unsigned arco = 9;
            constexpr float amplitude = pi / 6, abertura = 0.42f, junta = 2.75f;

            const float metade = fmodf(fase * 2, 1);
            const float aperto = suave(metade / 0.45f), volta = suave((metade - 0.55f) / 0.35f);
            const float repouso = pi / 4 - forca * amplitude / 2;
            const auto girar = [](Ponto a, float seno, float cosseno) -> Ponto {
                return {6.5f + a.x * cosseno - a.y * seno, -6.5f + a.x * seno + a.y * cosseno};
            };
            const auto cabeca = [](float angulo) -> Ponto { return {7 * sinf(angulo), -7 * cosf(angulo)}; };

            const float chave = repouso + forca * amplitude * (aperto - volta);
            const float s = sinf(chave), c = cosf(chave);
            p.contorno(2 * arco + 8, [&](unsigned i) -> Ponto {
                constexpr float passo = (junta - abertura) / (arco - 1);
                Ponto a;
                if (i < arco) a = cabeca(-abertura - passo * i);
                else if (i < arco + 4) a = cabo[i - arco];
                else if (i < 2 * arco + 4) a = cabeca(junta - passo * (i - arco - 4));
                else a = boca[i - 2 * arco - 4];
                return girar(a, s, c);
            }, CorIcone::Traco);

            const float porca = repouso + forca * amplitude * aperto;
            p.contorno(6, [&](unsigned i) -> Ponto {
                const float a = porca + i * pi / 3;
                return {6.5f + 2.6f * cosf(a), -6.5f + 2.6f * sinf(a)};
            }, CorIcone::Detalhe);
        }

        // A pasta abre e a folha sobe.
        inline void arquivo(Pincel& p, float fase, float forca) {
            static const Ponto fundo[] = {{-14, -9}, {-6, -9}, {-3, -6}, {11, -6}, {11, 11}, {-14, 11}};
            const float abre = forca * pulso(fase, 0.05f, 0.25f, 0.75f, 0.95f);
            const float sobe = forca * pulso(fase, 0.15f, 0.4f, 0.62f, 0.85f);
            p.contorno(fundo, CorIcone::Traco);
            if (sobe > 0.05f) {
                const float topo = -1 - 12 * sobe;
                const Ponto folha[] = {{-9, topo}, {6, topo}, {6, 10}, {-9, 10}};
                p.preencher(folha, CorIcone::Fundo);
                p.contorno(folha, CorIcone::Traco);
                if (topo + 4 < -2) p.linha({-6, topo + 4}, {3, topo + 4}, CorIcone::Detalhe);
                if (topo + 7 < -2) p.linha({-6, topo + 7}, {0, topo + 7}, CorIcone::Detalhe);
            }
            const float borda = -2 + 2 * abre;
            const Ponto frente[] = {{-14 + 4 * abre, borda}, {11 + 4 * abre, borda}, {11, 11}, {-14, 11}};
            p.preencher(frente, CorIcone::Fundo);
            p.contorno(frente, CorIcone::Traco);
        }

        // Cada ciclo avança um dente, por isso a repetição não tem emenda.
        inline void configuracoes(Pincel& p, float fase, float forca) {
            const float giro = forca * (fase < 0.5f ? fase : fase - 1) * pi / 4;
            p.contorno(32, [&](unsigned i) -> Ponto {
                static const Ponto dente[] = {{10, -0.25f}, {14, -0.17f}, {14, 0.17f}, {10, 0.25f}};
                const Ponto d = dente[i % 4]; // Raio e desvio do ângulo.
                const float a = giro + (i / 4) * pi / 4 + d.y;
                return {d.x * sinf(a), -d.x * cosf(a)};
            }, CorIcone::Traco);
            p.contorno(16, [](unsigned i) -> Ponto {
                return {4.5f * cosf(i * pi / 8), 4.5f * sinf(i * pi / 8)};
            }, CorIcone::Detalhe);
        }
    }

    struct IconeCategoria {
        uint16_t ciclo; // Em milissegundos.
        void (*desenhar)(Pincel&, float fase, float forca);
    };

    constexpr IconeCategoria iconesCategorias[] = {
        {2400, DesenhoCategoria::apps},
        {2400, DesenhoCategoria::modulos},
        {3200, DesenhoCategoria::ferramentas},
        {3000, DesenhoCategoria::arquivo},
        {1800, DesenhoCategoria::configuracoes}
    };
    static_assert(sizeof iconesCategorias / sizeof *iconesCategorias == quantidade,
                  "Cada categoria precisa de um ícone");

    // Proximidade 1 é a seleção no centro; 0 é uma vizinha em repouso.
    inline void desenharCategoria(QuadroIcone& quadro, size_t categoria, uint32_t tempo, float proximidade) {
        const auto& icone = iconesCategorias[categoria];
        quadro.limpar();
        Pincel pincel(quadro, 1 + proximidade);
        icone.desenhar(pincel, float(tempo % icone.ciclo) / icone.ciclo, proximidade);
    }

    // Mistura duas cores RGB565, de a (0) até b (1).
    inline uint16_t misturar(uint16_t a, uint16_t b, float k) {
        const auto canal = [=](int desloca, int mascara) -> int {
            const int de = a >> desloca & mascara, ate = b >> desloca & mascara;
            return int(lroundf(de + (ate - de) * k)) << desloca;
        };
        return uint16_t(canal(11, 31) | canal(5, 63) | canal(0, 31));
    }
}
