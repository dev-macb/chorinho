#pragma once
#include <core/Passeio.h>
#include <initializer_list>
#include <cstring>

namespace Passeio {
    struct Ponto { float x, y; };

    // Grade de pixels duplos, como na abertura. Um bit por ponto.
    struct Cena {
        static constexpr int largura = 120, altura = 67;
        uint8_t mapa[altura][largura / 8];

        struct Trecho { int inicio, fim; };

        // Limites em pixels, arredondados para bytes inteiros. Fim exclusivo.
        Trecho alteracao(int y, const Cena& anterior) const {
            int inicio = 0, fim = largura / 8;
            while (inicio < fim && mapa[y][inicio] == anterior.mapa[y][inicio]) ++inicio;
            while (fim > inicio && mapa[y][fim-1] == anterior.mapa[y][fim-1]) --fim;
            return {inicio * 8, fim * 8};
        }

        bool aceso(int x, int y) const {
            return mapa[y][x / 8] & (1 << (x % 8));
        }
        void ponto(int x, int y, bool ligado = true) {
            if (unsigned(x) >= largura || unsigned(y) >= altura) return;
            const unsigned mascara = 1 << (x % 8);
            if (ligado) mapa[y][x/8] |= mascara;
            else mapa[y][x/8] &= ~mascara;
        }
        void linha(Ponto a, Ponto b) {
            int x = lroundf(a.x), y = lroundf(a.y);
            const int fimX = lroundf(b.x), fimY = lroundf(b.y);
            const int dx = abs(fimX-x), dy = -abs(fimY-y);
            int erro = dx + dy;
            while (true) {
                ponto(x,y);
                if (x == fimX && y == fimY) return;
                const int dobro = 2*erro;
                if (dobro >= dy) { erro += dy; x += x < fimX ? 1 : -1; }
                if (dobro <= dx) { erro += dx; y += y < fimY ? 1 : -1; }
            }
        }
        template<class Transformar>
        void traco(Transformar transformar, std::initializer_list<Ponto> pontos) {
            auto anterior = transformar(*pontos.begin());
            for (auto it = pontos.begin()+1; it != pontos.end(); ++it) {
                const auto atual = transformar(*it);
                linha(anterior, atual);
                anterior = atual;
            }
        }

        // Apaga a parte da pata distante que ficaria visível através da outra.
        void ocultar(Ponto a, Ponto b) {
            const int n = int(fabsf(b.y-a.y));
            for (int i=0; i<n; ++i) {
                const int px = lroundf(a.x + (b.x-a.x)*i/n);
                ponto(px, lroundf(a.y)+i, false);
            }
        }

        void desenhar(uint32_t ms) {
            memset(mapa, 0, sizeof mapa);
            const Pose p = pose(ms);
            const float x = roundf(p.x), chao = roundf(p.y);
            const float lado = p.rumo < 0 ? -1 : 1;
            const float perfil = fabsf(p.rumo);
            const float pulso = sinf(volta*p.tempo*2.5f);
            const float passo = p.andando;
            const float baixo = p.farejo;
            const float y = chao + roundf(0.55f*sinf(volta*p.tempo*0.5f)
                                        - passo*fabsf(sinf(p.fase)));
            const auto corpo = [&](Ponto v) -> Ponto {
                return {x+lado*v.x*(0.54f+0.46f*perfil), y+v.y};
            };

            // Pernas em pares diagonais. A pata recua apoiada e avança pelo ar.
            for (int par : {-1,1}) {
                for (int frente : {-1,1}) {
                    const float fase = p.fase + (par*frente < 0 ? volta/2 : 0);
                    const float ciclo = fmodf(fase/volta, 1);
                    const float avanco = passo*(ciclo < 0.5f ? 3.5f-14*ciclo :
                                                        -3.5f+7*suave(2*ciclo-1));
                    const float eleva = ciclo < 0.5f ? 0 : -3*passo*sinf(fase);
                    const float raiz = frente*8.0f+par*2.5f;
                    const float pe = raiz+avanco+frente*baixo;
                    const float joelho = (raiz+pe)/2 - frente*(1+eleva/2);
                    const float sola = chao-y-eleva;
                    if (par < 0) {
                        traco(corpo, {{raiz-1,-9},{joelho-1,-5},{pe-1,sola-1},
                                     {pe+2,sola-1},{pe+1,sola-3},{joelho+1,-5},{raiz+1,-9}});
                    } else {
                        ocultar(corpo({raiz,-9}), corpo({joelho,-5}));
                        ocultar(corpo({joelho,-5}), corpo({pe,sola}));
                        traco(corpo, {{raiz-2,-10},{joelho-1,-5},{pe-1,sola},
                                     {pe+3,sola},{pe+2,sola-2},{pe+1,sola-2},{joelho+1,-5},{raiz+2,-10}});
                    }
                }
            }
            // Cauda curvada, com a ponta acompanhando o abano.
            const float cauda = 4*p.abano;
            traco(corpo, {{-12,-16},{-17,-18},{-20,-23+cauda},{-22,-24+cauda},
                          {-23,-22+cauda},{-20,-17+cauda/2},{-17,-14},{-13,-13}});
            traco(corpo, {{-10,-9},{-13,-11},{-13,-15},{-11,-18},{-6,-19},
                          {4,-19},{8,-18+baixo*2},{11,-21+baixo*9}});
            traco(corpo, {{-6,-9},{-2,-10},{4,-10},{9,-9}});
            traco(corpo, {{12,-10},{13,-13+baixo*2},{15,-15+baixo*4}});

            // Inclinação da cabeça em torno do pescoço e pequenos movimentos do focinho.
            const float angulo = baixo*0.69f - 0.09f + 0.055f*sinf(volta*p.tempo);
            const float c = cosf(angulo), s = sinf(angulo);
            const float cx = x+p.rumo*(15+baixo*1.5f);
            const float cy = y-21+baixo*(11+pulso*0.8f);
            const auto cabeca = [&](Ponto v) -> Ponto {
                return {cx+lado*(c*v.x-s*v.y), cy+s*v.x+c*v.y};
            };
            // Limpa os traços que ficam atrás da cabeça na virada.
            for (int j=-6;j<=6;++j)
                for (int i=-6;i<=6;++i)
                    if (i*i+j*j<42) ponto(lroundf(cx)+i,lroundf(cy)+j,false);
            const float orelha = passo*sinf(p.fase*2)*1.5f + baixo;
            if (perfil < 0.44f) {
                for (int dir : {-1,1}) {
                    const auto face = [&](Ponto v) -> Ponto {return {cx+dir*v.x,cy+v.y};};
                    traco(face, {{0,-6},{4,-6},{7,-3},{6,3},{3,6},{0,6}});
                    traco(face, {{5,-5},{9,-4},{10,1},{8,3},{6,2}});
                    traco(face, {{3,0},{3,p.piscar ? 0.f : 1.f}});
                }
                traco(cabeca, {{-1,3},{1,3},{0,4},{-1,3}});
            } else {
                traco(cabeca, {{-6,-2},{-4,-6},{1,-7},{5,-6},{7,-3},{7,-1},
                               {11,0},{11,3},{9,5},{4,5},{1,6},{-2,5}});
                traco(cabeca, {{-2,-5},{-6,-6},{-9-orelha,-2},{-9-orelha,3},
                               {-7-orelha,5},{-4,4},{-2,0},{-2,-3}});
                traco(cabeca, {{9,0},{9,1},{10,2},{11,1}});
                traco(cabeca, {{4,-2},{4,p.piscar ? -2.f : -1.f}});
                if (p.piscar) traco(cabeca, {{3,-2},{5,-2}});
                if (baixo < 0.3f) traco(cabeca, {{6,5},{6,7},{8,7},{8,5}});
                if (baixo > 0.8f) {
                    const auto nariz = cabeca({11,1});
                    const float d = 4+2*pulso;
                    linha({nariz.x+lado*d,nariz.y-2},{nariz.x+lado*(d+1),nariz.y-3});
                    linha({nariz.x+lado*(d+1),nariz.y},{nariz.x+lado*(d+2),nariz.y});
                }
            }
        }
    };
}
