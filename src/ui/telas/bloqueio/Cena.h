#pragma once
#include <core/bloqueio/Chorinho.h>
#include <cstring>
#include <initializer_list>

namespace Bloqueio {
    struct Ponto { float x, y; };

    enum Cor : uint8_t { Fundo, Azul, Laranja, Cinza, Escuro, totalCores };

    // Grade de pixels duplos, com quatro bits de cor por ponto.
    struct Cena {
        static constexpr int largura = 120, altura = 67;
        // As linhas anteriores pertencem ao cabeçalho.
        static constexpr int topo = 11;
        uint8_t mapa[altura][largura / 2];
        Cor cor;

        struct Trecho { int inicio, fim; };

        // Limites em pontos, arredondados para bytes inteiros. Fim exclusivo.
        Trecho alteracao(int y, const Cena& anterior) const {
            int inicio = 0, fim = largura / 2;
            while (inicio < fim && mapa[y][inicio] == anterior.mapa[y][inicio]) ++inicio;
            while (fim > inicio && mapa[y][fim-1] == anterior.mapa[y][fim-1]) --fim;
            return {inicio * 2, fim * 2};
        }

        Cor em(int x, int y) const { return Cor(mapa[y][x / 2] >> (x % 2 * 4) & 15); }

        void ponto(int x, int y, Cor valor) {
            if (unsigned(x) >= unsigned(largura) || unsigned(y) >= unsigned(altura)) return;
            uint8_t& par = mapa[y][x / 2];
            const int desloca = x % 2 * 4;
            par = uint8_t((par & ~(15 << desloca)) | (valor << desloca));
        }
        void ponto(int x, int y) { ponto(x, y, cor); }

        void linha(Ponto a, Ponto b) {
            int x = lroundf(a.x), y = lroundf(a.y);
            const int fimX = lroundf(b.x), fimY = lroundf(b.y);
            const int dx = abs(fimX - x), dy = -abs(fimY - y);
            int erro = dx + dy;
            while (true) {
                ponto(x, y);
                if (x == fimX && y == fimY) return;
                const int dobro = 2 * erro;
                if (dobro >= dy) { erro += dy; x += x < fimX ? 1 : -1; }
                if (dobro <= dx) { erro += dx; y += y < fimY ? 1 : -1; }
            }
        }

        using Lista = std::initializer_list<Ponto>;
        struct Livre { Ponto operator()(Ponto p) const { return p; } };

        template<class Transformar>
        void traco(Transformar f, Lista pontos, bool fechar = false) {
            Ponto anterior = f(*pontos.begin());
            const Ponto primeiro = anterior;
            for (auto p = pontos.begin() + 1; p != pontos.end(); ++p) {
                const Ponto atual = f(*p);
                linha(anterior, atual);
                anterior = atual;
            }
            if (fechar) linha(anterior, primeiro);
        }

        // Preenche o polígono com o fundo, para esconder o que está atrás.
        template<class Transformar>
        void apagar(Transformar f, Lista pontos) {
            constexpr unsigned maximo = 16;
            Ponto p[maximo];
            unsigned n = 0;
            float menor = altura, maior = 0;
            for (const Ponto& original : pontos) {
                if (n == maximo) break;
                p[n] = f(original);
                menor = fminf(menor, p[n].y);
                maior = fmaxf(maior, p[n].y);
                ++n;
            }
            for (int y = int(ceilf(fmaxf(menor, 0))); y <= maior && y < altura; ++y) {
                float cruza[maximo];
                unsigned total = 0;
                for (unsigned i = 0; i < n; ++i) {
                    const Ponto a = p[i], b = p[(i + 1) % n];
                    if ((a.y <= y) == (b.y <= y)) continue;
                    const float x = a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y);
                    unsigned j = total++;
                    for (; j && cruza[j-1] > x; --j) cruza[j] = cruza[j-1];
                    cruza[j] = x;
                }
                for (unsigned i = 0; i + 1 < total; i += 2)
                    for (int x = lroundf(cruza[i]); x <= lroundf(cruza[i+1]); ++x) ponto(x, y, Fundo);
            }
        }

        template<class Transformar>
        void opaco(Transformar f, Lista pontos) {
            apagar(f, pontos);
            traco(f, pontos, true);
        }

        void sombra(int x, int y, int raio) {
            for (int j = 0; j < 2; ++j)
                for (int i = -raio + 3*j; i <= raio - 3*j; ++i)
                    if ((x + i + j) % 2 == 0) ponto(x + i, y + j, Cinza);
        }

        static Cor destaque(const Motor& m, Item item) { return m.cena() == item ? Laranja : Azul; }

        void cenario(const Motor& m) {
            const Livre livre;
            cor = Escuro;
            // Fundo: colinas pontilhadas, para parecerem distantes.
            for (int x = 0; x < largura; x += 2) {
                ponto(x, lroundf(39 - 5*sinf(x/17.0f + 0.6f) - 2*sinf(x/7.0f)));
                if (x % 4 == 0) ponto(x, 45);
            }
            cor = Azul;
            // Meio: casinha em três quartos, apoiada mais atrás que o cachorro.
            opaco(livre, {{7,52},{7,37},{15,27},{23,37},{23,52}});
            opaco(livre, {{23,37},{35,34},{35,48},{23,52}});
            opaco(livre, {{15,25},{28,23},{38,34},{25,38}});
            traco(livre, {{15,25},{4,38}});
            traco(livre, {{11,52},{11,45},{13,42},{17,42},{19,45},{19,52}});
            // Chão: traços maiores e mais espaçados perto de quem olha.
            struct Faixa { int y, n, vao, inicio; };
            static const Faixa faixas[] = {{49,2,13,44},{54,4,23,41},{62,7,37,14}};
            cor = Escuro;
            for (const auto& f : faixas)
                for (int x = f.inicio; x < largura - 2; x += f.n + f.vao)
                    for (int i = 0; i <= f.n; ++i) ponto(x + i, f.y);
            if (m.antena > 0) antena(m);
        }

        void antena(const Motor& m) {
            const Livre livre;
            cor = destaque(m, Item::Wifi);
            linha({15,25}, {15, roundf(25 - 8*m.antena)});
            if (m.antena >= 1) {
                traco(livre, {{12,18},{15,22},{18,18}});
                traco(livre, {{14,16},{15,15},{16,16},{15,17}}, true);
            }
            if (m.cena() != Item::Wifi || m.sentar <= 0.5f) return;
            // Dois arcos acendem em sequência, do menor para o maior.
            for (int i = 0; i < int(m.t / 0.4f) % 3; ++i)
                for (int lado : {-1, 1}) {
                    const float r = 6 + 2*i;
                    const auto onda = [=](Ponto a) -> Ponto {
                        return {15 + lado*r*cosf(a.x), 16 + r*sinf(a.x)};
                    };
                    traco(onda, {{-0.55f,0},{-0.2f,0},{0.2f,0},{0.55f,0}});
                }
        }

        void osso(const Motor& m) {
            if (m.osso <= 0) return;
            const float y = linhaChao - 3 + roundf(8*(1 - m.osso) + 4*m.enterrado);
            const auto f = [=](Ponto p) -> Ponto {
                return {ossoX + p.x, fminf(y + p.y, linhaChao + 2)};
            };
            cor = destaque(m, Item::Sd);
            opaco(f, {{0,-1},{-1,-2},{0,-3},{2,-2},{18,-2},{20,-3},{21,-2},{20,0},
                      {21,1},{20,2},{18,1},{2,1},{0,2},{-1,1}});
        }

        void buraco(const Motor& m) {
            const float h = roundf(5*m.enterrado), x = roundf(m.x), y = linhaChao + 1;
            if (h <= 1) return;
            const auto f = [=](Ponto p) -> Ponto { return {x + p.x, y + p.y}; };
            cor = Escuro;
            traco(f, {{-38,0},{-34,-h},{-30,-1-h},{-25,0}});
            traco(f, {{11,0},{14,2},{21,2},{24,0}});
        }

        // A terra sai das patas, passa por cima do lombo e cai no monte.
        void terra(const Motor& m) {
            if (m.cava < 0.5f) return;
            cor = Cinza;
            for (int i = 0; i < 8; ++i) {
                const float k = fmodf(m.faseCava/volta/2.5f + i/8.0f, 1);
                const int x = lroundf(m.x + 12 - (40 + i%3*4)*k);
                const int y = lroundf(linhaChao + 1 - 4*(25 + i%4*4)*k*(1 - k));
                ponto(x, y);
                ponto(x + 1, y);
                if (i % 2) ponto(x, y - 1);
            }
        }

        void pote(const Motor& m) {
            if (m.pote <= 0) return;
            const float base = linhaChao + poteProf, y = base + roundf(8*(1 - m.pote));
            const auto f = [=](Ponto p) -> Ponto { return {poteX + p.x, fminf(base, y + p.y)}; };
            if (m.pote >= 1) sombra(int(poteX), int(base) + 1, 8);
            cor = destaque(m, Item::Baixa);
            opaco(f, {{-6,-5},{6,-5},{7,0},{-7,0}});
            if (m.racao < 0.5f) traco(f, {{-4,-3},{4,-3}});
            cor = destaque(m, Item::Carregando);
            const int monte = lroundf(3*m.racao);
            for (int j = 0; j < monte; ++j)
                for (int i = -5 + j; i <= 5 - j; ++i)
                    if ((i + j) % 2 == 0) ponto(int(poteX) + i, int(fminf(base, y - 6 - j)));
        }

        void passaro(const Motor& m) {
            const auto& p = m.passaro;
            if (p.x > 125) return;
            const float x = roundf(p.x), y = roundf(p.y), lado = p.lado;
            if (p.x > 45 && p.y > 24) sombra(int(x), int(linhaChao) + 2, p.y > 50 ? 4 : 3);
            const float a = p.bicando ? 0.75f : 0, c = cosf(a), s = sinf(a);
            const auto f = [=](Ponto q) -> Ponto {
                return {x + lado*(c*q.x - s*(q.y + 2)), y - 2 + s*q.x + c*(q.y + 2)};
            };
            cor = destaque(m, Item::Bluetooth);
            opaco(f, {{-7,-5},{-3,-5},{0,-7},{1,-9},{3,-9},{5,-7},{4,-3},{2,-1},{-2,-1},{-4,-3}});
            traco(f, {{5,-7},{7,-6}});
            traco(f, {{3,-7},{3,-7}});
            if (p.voando) {
                if (sinf(volta*m.t*4) > 0) opaco(f, {{-2,-5},{-4,-12},{1,-6}});
                else opaco(f, {{-2,-4},{-5,2},{1,-3}});
                return;
            }
            traco(f, {{-2,-4},{1,-4}});
            linha({x - 1, y - 1}, {x - 1, y});
            linha({x + 1, y - 1}, {x + 1, y});
        }

        void bola(const Motor& m) {
            const auto& b = m.bola;
            const float x = roundf(b.x), y = roundf(linhaChao - 2 + b.prof - b.y);
            if (x < -5) return;
            sombra(int(x), lroundf(linhaChao + b.prof) + 1, 4);
            cor = destaque(m, Item::Relogio);
            opaco([=](Ponto p) -> Ponto { return {x + p.x, y + p.y}; },
                  {{-1,-3},{1,-3},{3,-1},{3,1},{1,3},{-1,3},{-3,1},{-3,-1}});
            ponto(int(x) + lroundf(cosf(b.x/3)), int(y) + lroundf(sinf(b.x/3)));
        }

        void cachorro(const Motor& m) {
            const float t = m.t, x = roundf(m.x), lado = m.rumo < 0 ? -1 : 1;
            const float solo = linhaChao + roundf(m.prof), chao = solo - roundf(m.salto);
            const float perfil = fabsf(m.rumo), escala = 0.54f + 0.46f*perfil;
            const float pulso = sinf(volta*t*2.5f), passo = m.andando, baixo = m.farejo;
            const float y = chao + roundf(8*m.deitar + 0.55f*sinf(volta*t*0.5f)
                                          - passo*fabsf(sinf(m.fase)));
            const float piscaA = fmodf(t, 4.7f), piscaB = fmodf(t, 7.3f);
            const bool pisca = m.sono || (m.cansado && fmodf(t, 3.1f) > 0.7f) ||
                               (piscaA > 2.2f && piscaA < 2.36f) || (piscaB > 5 && piscaB < 5.12f);
            const float abano = sinf(m.faseRabo + 0.8f*sinf(volta*t/4)) * (m.sono || m.cansado ? 0.15f : 1);
            // Sentar baixa o quadril; o arco baixa o peito.
            const float sentar = m.sentar, arco = m.arco;
            const auto desvio = [=](float px) -> float {
                const float frente = limitar((px + 8)/16, 0, 1);
                return sentar*(8*limitar((8 - px)/16, 0, 1) - 2*frente) + 6*arco*frente;
            };
            const auto pata = [=](Ponto p) -> Ponto { return {x + lado*p.x*escala, y + p.y}; };
            const auto corpo = [=](Ponto p) -> Ponto { return pata({p.x, p.y + desvio(p.x)}); };

            sombra(lroundf(x + roundf(3*m.rumo)), int(solo) + 1, lroundf(10 + 9*perfil));
            cor = Azul;
            // Pernas em pares diagonais. A pata recua apoiada e avança pelo ar.
            for (int par : {-1, 1}) for (int frente : {-1, 1}) {
                const bool dianteira = frente > 0;
                const float fase = fmodf(m.fase + (par*frente < 0 ? volta/2 : 0), volta);
                const float ciclo = fase/volta;
                const float dobra = fmaxf(m.deitar, dianteira ? arco : sentar);
                const float golpe = dianteira ? m.cava : 0;
                const float giro = m.faseCava + (par > 0 ? volta/2 : 0);
                const float avanco = passo*(ciclo < 0.5f ? 3.5f - 14*ciclo : -3.5f + 7*suave(2*ciclo - 1))
                                     + golpe*5*cosf(giro);
                const float eleva = (ciclo < 0.5f ? 0 : -3*passo*sinf(fase)) + golpe*4*fmaxf(0, -sinf(giro));
                const float raiz = frente*8 + par*2.5f, dy = desvio(raiz);
                const float pe = raiz + avanco + (1 - dobra)*frente*baixo
                                 + dobra*(dianteira ? 7 : 5 - 3*sentar) + (dianteira ? 2*sentar : 0);
                const float joelho = (raiz + pe)/2 - frente*(1 + eleva/2)*(1 - dobra);
                const float joelhoY = -5 - 4*dobra + dy, sola = chao - y - eleva;
                if (par < 0) {
                    opaco(pata, {{raiz-1,-9+dy},{joelho-1,joelhoY},{pe-1,sola-1},{pe+2,sola-1},
                                 {pe+1,sola-3+2*dobra},{joelho+1,joelhoY},{raiz+1,-9+dy}});
                } else {
                    const Lista perna = {{raiz-2,-10+dy},{joelho-1,joelhoY},{pe-1,sola},{pe+3,sola},
                                         {pe+2,sola-2},{pe+1,sola-2},{joelho+1,joelhoY},{raiz+2,-10+dy}};
                    apagar(pata, perna);
                    traco(pata, perna);
                }
            }
            // Cauda curvada, com a ponta acompanhando o abano.
            const float cauda = 4*abano;
            opaco(corpo, {{-12,-16},{-17,-18},{-20,-23+cauda},{-22,-24+cauda},{-23,-22+cauda},
                          {-20,-17+cauda/2},{-17,-14},{-13,-13}});
            apagar(corpo, {{-10,-10},{-13,-11},{-13,-15},{-11,-18},{-6,-19},{4,-19},{8,-18+baixo*2},
                           {11,-21+baixo*9},{15,-15+baixo*4},{12,-10}});
            traco(corpo, {{-10,-9},{-13,-11},{-13,-15},{-11,-18},{-6,-19},{4,-19},{8,-18+baixo*2},{11,-21+baixo*9}});
            traco(corpo, {{-6,-9},{-2,-10},{4,-10},{9,-9}});
            traco(corpo, {{12,-10},{13,-13+baixo*2},{15,-15+baixo*4}});
            if (perfil >= 0.44f) {
                cor = Laranja;
                traco(corpo, {{8,-17+baixo*2},{11,-13+baixo*2},{13,-12+baixo*2}});
                cor = Azul;
            }

            // Inclinação da cabeça em torno do pescoço e pequenos movimentos do focinho.
            const float angulo = baixo*0.69f - 0.09f + 0.055f*sinf(volta*t)*(m.sono ? 0.3f : 1) - 0.45f*m.olharAlto;
            const float c = cosf(angulo), s = sinf(angulo);
            const float cx = x + m.rumo*(15 + baixo*1.5f);
            const float cy = y - 21 + desvio(15)*(1 - 0.6f*m.cava) + baixo*(11 + (m.deitar > 0 ? 0 : pulso*0.8f));
            const auto cabeca = [=](Ponto p) -> Ponto {
                return {cx + lado*(c*p.x - s*p.y), cy + s*p.x + c*p.y};
            };
            // Limpa os traços que ficam atrás da cabeça na virada.
            for (int j = -6; j <= 6; ++j) for (int i = -6; i <= 6; ++i)
                if (i*i + j*j < 42) ponto(lroundf(cx) + i, lroundf(cy) + j, Fundo);
            const float orelha = passo*sinf(m.fase*2 - 0.6f)*1.5f + baixo;
            if (perfil < 0.44f) {
                for (int d : {-1, 1}) {
                    const auto face = [=](Ponto p) -> Ponto { return {cx + d*p.x, cy + p.y}; };
                    traco(face, {{0,-6},{4,-6},{7,-3},{6,3},{3,6},{0,6}});
                    opaco(face, {{4,-6},{8,-5},{10,0},{9,4},{7,4},{6,0}});
                    traco(face, {{3,0},{3,pisca ? 0.0f : 1.0f}});
                }
                traco(cabeca, {{-1,3},{1,3},{0,4}}, true);
                cor = Laranja;
                traco([=](Ponto p) -> Ponto { return {cx + p.x, cy + p.y}; },
                      {{-4,7},{-1,8},{0,9},{1,8},{4,7}});
                return;
            }
            opaco(cabeca, {{-6,-2},{-4,-6},{1,-7},{5,-6},{7,-3},{7,-1},{11,0},{11,3},{9,5},{4,5},{1,6},{-2,5}});
            // A orelha cobre a cabeça, o pescoço e a coleira. Em pé, segue o segundo contorno.
            const float alta = m.orelhas;
            const auto entre = [=](float ax, float ay, float bx, float by) -> Ponto {
                return {ax + (bx - ax)*alta, ay + (by - ay)*alta};
            };
            opaco(cabeca, {entre(-1,-5, 0,-4), entre(-4,-5, -4,-4), entre(-6-orelha*0.5f,-1, -6,-8),
                           entre(-7-orelha,4, -6,-12), entre(-6-orelha,7, -5,-14),
                           entre(-4-orelha*0.7f,7, -3,-12), entre(-2,3, -1,-9), entre(0,-2, 1,-5)});
            traco(cabeca, {{9,0},{9,1},{10,2},{11,1}});
            if (pisca) traco(cabeca, {{3,-2},{5,-2}});
            else traco(cabeca, {{4,-2},{4,-1}});
            if (baixo < 0.3f && !m.sono) traco(cabeca, {{6,5},{6,7},{8,7},{8,5}});
            if (baixo > 0.85f && m.deitar <= 0 && m.cena() == Item::Livre) {
                const Ponto nariz = cabeca({11,1});
                const float d = 4 + 2*pulso;
                linha({nariz.x + lado*d, nariz.y - 2}, {nariz.x + lado*(d + 1), nariz.y - 3});
                linha({nariz.x + lado*(d + 1), nariz.y}, {nariz.x + lado*(d + 2), nariz.y});
            }
            if (m.sono) for (float atraso : {0.0f, 0.5f}) {
                const float k = fmodf(t/2.4f + atraso, 1), n = k > 0.5f ? 3 : 2;
                const float zx = roundf(cx + lado*(4 + 9*k)), zy = roundf(cy - 10 - 13*k);
                traco([=](Ponto p) -> Ponto { return {zx + p.x*n, zy + p.y*n}; }, {{0,0},{1,0},{0,1},{1,1}});
            }
        }

        // Primeiro plano: moitas que passam na frente de tudo.
        void moitas() {
            cor = Escuro;
            struct Moita { float x, h; };
            static const Moita lista[] = {{5,6},{92,5},{112,8}};
            for (const auto& m : lista) {
                linha({m.x - 1, 66}, {m.x - 4, 66 - m.h*0.6f});
                linha({m.x, 66}, {m.x, 66 - m.h});
                linha({m.x + 1, 66}, {m.x + 4, 66 - m.h*0.7f});
            }
        }

        void desenhar(const Motor& m) {
            memset(mapa, 0, sizeof mapa);
            cenario(m);
            const bool naCena = m.passaro.chamado || m.passaro.x > 45;
            if (!naCena) passaro(m);
            // Quem está mais ao fundo é desenhado antes.
            const float camadas[] = {poteProf, -0.2f, m.bola.prof, m.prof};
            void (Cena::*const objetos[])(const Motor&) = {&Cena::pote, &Cena::osso, &Cena::bola, &Cena::cachorro};
            buraco(m);
            bool feito[4] = {};
            for (int n = 0; n < 4; ++n) {
                int fundo = -1;
                for (int i = 0; i < 4; ++i)
                    if (!feito[i] && (fundo < 0 || camadas[i] < camadas[fundo])) fundo = i;
                feito[fundo] = true;
                (this->*objetos[fundo])(m);
            }
            terra(m);
            if (naCena) passaro(m);
            moitas();
        }
    };
}
