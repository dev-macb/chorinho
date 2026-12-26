#pragma once
#include "Notificacoes.h"
#include <cmath>

namespace Bloqueio {
    constexpr float volta = 6.2831853f;
    constexpr uint32_t passoMs = 40;
    constexpr float dt = passoMs * 0.001f;

    // Posições na grade de 120 x 67 pontos.
    constexpr float linhaChao = 58;
    constexpr float ossoX = 87, telhadoX = 31, telhadoY = 26, poteX = 44, poteProf = -4;

    inline float limitar(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
    inline float suave(float v) {
        v = limitar(v, 0, 1);
        return v * v * (3 - 2 * v);
    }
    inline float rumoA(float v, float alvo, float passo) {
        return v < alvo ? fminf(alvo, v + passo) : fmaxf(alvo, v - passo);
    }

    // Movimento do cachorro e dos objetos, em passos fixos de 40 ms.
    // Cada cena tem entrada, ciclo e saída e só troca no fim do ciclo.
    class Motor {
    public:
        // A profundidade (prof) é negativa ao fundo e positiva à frente.
        struct Bola { float x = -8, y = 0, prof = 2; bool solta = true; } bola;
        struct Passaro {
            float x = 128, y = 14, vel = 0, lado = -1;
            bool voando = false, bicando = false, chamado = false;
            float alvoX = 0, alvoY = 0;
        } passaro;

        float t = 0, x = 60, rumo = 1, prof = 0, fase = 0, andando = 0;
        // Poses de 0 a 1, exceto o salto, em pontos.
        float deitar = 0, farejo = 0, sentar = 0, arco = 0, orelhas = 0, olharAlto = 0;
        float cava = 0, salto = 0, alegria = 0, faseRabo = 0, faseCava = 0;
        bool sono = false, cansado = false;
        float osso = 0, enterrado = 0, pote = 0, racao = 0, antena = 0;

        explicit Motor(uint32_t semente = 1) : acaso(semente ? semente : 1) {}

        Item cena() const { return atual; }
        bool emCiclo() const { return ciclo; }
        bool bateriaBaixa() const { return baixa; }
        const Pilha& notificacoes() const { return pilha; }

        // Um bit por ícone, na ordem de Item.
        uint8_t icones() const {
            uint8_t mapa = 0;
            for (unsigned i = 0; i < totalIcones; ++i)
                if (pilha.ativa(Item(i))) mapa |= 1u << i;
            return mapa;
        }

        void notificar(const Sinais& s) {
            baixa = Bloqueio::bateriaBaixa(baixa, s.nivel, s.carregando);
            operando = s.operando;
            pilha.definir(Item::Wifi, s.wifi);
            pilha.definir(Item::Bluetooth, s.bluetooth);
            pilha.definir(Item::Relogio, s.relogio);
            pilha.definir(Item::Sd, s.sd);
            pilha.definir(Item::Carregando, s.carregando || s.indicioCarga);
            pilha.definir(Item::Baixa, baixa);
        }

        void passo() {
            // A volta de uma hora preserva a precisão do float sem quebrar as oscilações.
            instante = (instante + 1) % (3600000 / passoMs);
            t = instante * dt;
            tempo += dt;
            // O limite evita laço infinito se nenhuma tarefa consumir o quadro.
            for (int i = 0; i < 16; ++i) {
                if (primeira == total) decidir();
                if (primeira == total) continue;
                const Fim fim = executar(fila[primeira]);
                if (fim != Fim::Continua) { ++primeira; preparar(); }
                if (fim != Fim::SemQuadro) break;
            }
            rumo = rumoA(rumo, alvoRumo, 5 * dt);
            if (andando > 0.3f) prof = rumoA(prof, alvoProf, 5 * dt);
            faseRabo = fmodf(faseRabo + volta * 1.625f * (1 + 0.8f * alegria) * dt, volta);
            faseCava = fmodf(faseCava + volta * 2.5f * dt, 5 * volta);
            moverObjetos();
        }

    private:
        enum class Fim { Continua, Termina, SemQuadro };
        enum class Tipo : uint8_t { Anima, Vira, Vai, Anda, Espera, Gesto, Pousa, Volta };
        enum class Gesto : uint8_t { Nenhum, Roer, Ciscar, Pular, Baixar, Escutar, Suspirar, Comer };
        struct Tarefa {
            Tipo tipo = Tipo::Espera;
            Gesto gesto = Gesto::Nenhum;
            float Motor::*campo = nullptr;
            float alvo = 0, valor = 0; // Destino e duração, ou velocidade máxima.
            int lado = 1;
            bool dorme = false;
        };

        static constexpr uint8_t etapaFim = 255;

        Pilha pilha;
        Item atual = Item::Livre;
        bool ciclo = false, operando = false, baixa = false, iniciado = false;
        uint8_t etapa = etapaFim, ultima = 255;
        float tempo = 0, alvoRumo = 1, alvoProf = 0, vel = 0;
        uint32_t instante = 0, acaso;

        Tarefa fila[8];
        unsigned primeira = 0, total = 0;
        float decorrido = 0, inicial = 0;
        uint8_t parte = 0;
        // Ponto de partida da corrida atrás da bolinha.
        float x0 = 0, bola0 = 0, prof0 = 0, bolaProf0 = 0, percurso = 0;

        float sorteio() {
            acaso ^= acaso << 13;
            acaso ^= acaso >> 17;
            acaso ^= acaso << 5;
            return (acaso >> 8) / 16777216.0f;
        }

        bool mudou() const { return pilha.pedeTroca(atual, tempo); }
        bool presente(Item item) const { return pilha.ativa(item) || atual == item; }

        void preparar() { decorrido = 0; parte = 0; }

        Tarefa& incluir(Tipo tipo) {
            if (primeira == total) { primeira = total = 0; preparar(); }
            Tarefa& nova = fila[total++];
            nova = Tarefa();
            nova.tipo = tipo;
            return nova;
        }
        void anima(float Motor::*campo, float alvo, float segundos) {
            Tarefa& nova = incluir(Tipo::Anima);
            nova.campo = campo;
            nova.alvo = alvo;
            nova.valor = segundos;
        }
        void vira(int lado) { incluir(Tipo::Vira).lado = lado; }
        void espera(float segundos, bool dorme = false) {
            Tarefa& nova = incluir(Tipo::Espera);
            nova.valor = segundos;
            nova.dorme = dorme;
        }
        void gesto(Gesto qual, float segundos) {
            Tarefa& nova = incluir(Tipo::Gesto);
            nova.gesto = qual;
            nova.valor = segundos;
        }
        void anda(float destino, float maxima) {
            Tarefa& nova = incluir(Tipo::Anda);
            nova.alvo = destino;
            nova.valor = maxima;
        }
        // Vai até um objeto e termina na profundidade dele, virado para o lado certo.
        void vai(float destino, float maxima, float profundidade, int lado) {
            alvoProf = profundidade;
            Tarefa& nova = incluir(Tipo::Vai);
            nova.alvo = destino;
            nova.valor = maxima;
            nova.lado = lado;
        }

        void mover(float lado, float alvo) {
            vel = rumoA(vel, alvo, 70 * dt);
            x += lado * vel * dt;
            avancarPassada(vel * dt / 14);
            andando = limitar(vel / 10, 0, 1);
        }
        void avancarPassada(float voltas) { fase = fmodf(fase + volta * voltas, volta); }

        Fim caminhar(const Tarefa& tarefa) {
            if (parte == 0) {
                const float falta = tarefa.alvo - x, distancia = fabsf(falta);
                if (!mudou() && distancia >= 0.6f) {
                    const float lado = falta < 0 ? -1 : 1;
                    alvoRumo = lado;
                    mover(lado, rumo * lado > 0.6f ?
                          fminf(tarefa.valor, fminf(sqrtf(100 * distancia), distancia / dt)) : 0);
                    return Fim::Continua;
                }
                parte = 1;
            }
            if (parte == 1) {
                if (vel > 0) {
                    mover(rumo < 0 ? -1 : 1, 0);
                    return Fim::Continua;
                }
                if (tarefa.tipo == Tipo::Anda) return Fim::SemQuadro;
                parte = 2;
            }
            if (parte == 2) {
                if (!mudou() && fabsf(prof - alvoProf) > 0.05f) {
                    andando = rumoA(andando, 0.6f, 4 * dt);
                    avancarPassada(dt);
                    return Fim::Continua;
                }
                parte = 3;
                inicial = andando;
                decorrido = 0;
            }
            if (andando > 0) {
                decorrido += dt;
                andando = decorrido >= 0.2f ? 0 : inicial * (1 - suave(decorrido / 0.2f));
                return Fim::Continua;
            }
            if (mudou() || rumo == tarefa.lado) return Fim::SemQuadro;
            alvoRumo = tarefa.lado;
            return Fim::Continua;
        }

        void gesticular(Gesto qual, float s) {
            switch (qual) {
                case Gesto::Nenhum: break;
                case Gesto::Roer:
                    farejo = rumoA(farejo, 0.52f + 0.10f * sinf(volta * s), 2 * dt);
                    break;
                case Gesto::Ciscar:
                    // Convida para brincar enquanto o passarinho cisca.
                    passaro.bicando = fmodf(s, 0.8f) < 0.35f;
                    alegria = rumoA(alegria, 1, 3 * dt);
                    break;
                case Gesto::Pular:
                    passaro.bicando = false;
                    chamar(80 + 7 * sinf(volta * s / 1.7f), 30 + 3 * sinf(volta * s / 0.85f));
                    olharAlto = rumoA(olharAlto, 1, 4 * dt);
                    salto = 4 * fabsf(sinf(volta * s / 1.7f));
                    break;
                case Gesto::Baixar:
                    salto = 0;
                    chamar(79, linhaChao + 2);
                    olharAlto = rumoA(olharAlto, 0, 2.5f * dt);
                    break;
                case Gesto::Escutar:
                    // Orelhas em pé, com uma mexida rápida no meio do ciclo.
                    orelhas = rumoA(orelhas, s > 2 && s < 2.8f ?
                                    0.65f + 0.35f * cosf(volta * (s - 2) / 0.4f) : 1, 4 * dt);
                    olharAlto = rumoA(olharAlto, 0.75f + 0.2f * sinf(volta * s / 4), 3 * dt);
                    break;
                case Gesto::Suspirar:
                    // Levanta um pouco a cabeça, olha o pote e volta a baixar.
                    farejo = rumoA(farejo, s > 1.5f && s < 3 ? 0.42f : 0.64f, 0.4f * dt);
                    break;
                case Gesto::Comer:
                    alegria = rumoA(alegria, 1, 2 * dt);
                    farejo = 0.92f + 0.08f * sinf(volta * s / 0.6f);
                    break;
            }
        }

        Fim correr() {
            const float k = suave(decorrido / 1.8f), antes = x;
            decorrido += dt;
            const float seguinte = percurso + dt / 4;
            const bool terminou = ciclo && seguinte >= 1 && mudou();
            percurso = terminou ? 0 : seguinte >= 1 ? seguinte - 1 : seguinte;
            const float f = volta * percurso, adiante = f + volta * 0.07f;
            x = x0 + (60 - 26 * cosf(f) - x0) * k;
            bola.x = bola0 + (60 - 46 * cosf(adiante) - bola0) * k;
            // A volta é uma elipse: vai pela frente e retorna pelo fundo.
            prof = alvoProf = prof0 + (4 * sinf(f) - prof0) * k;
            bola.prof = bolaProf0 + (5 * sinf(adiante) - bolaProf0) * k;
            bola.y = 5 * fabsf(sinf(3 * f) * sinf(f)) * k;
            const float v = (x - antes) / dt;
            if (fabsf(v) > 4) alvoRumo = v < 0 ? -1 : 1;
            avancarPassada(fabsf(v) * dt / 17);
            andando = rumoA(andando, limitar(fabsf(v) / 14, 0, 1), 5 * dt);
            if (k >= 1 && !ciclo) comecarCiclo();
            return terminou ? Fim::Termina : Fim::Continua;
        }

        Fim executar(const Tarefa& tarefa) {
            switch (tarefa.tipo) {
                case Tipo::Anima:
                    if (decorrido == 0) inicial = this->*tarefa.campo;
                    decorrido += dt;
                    if (decorrido >= tarefa.valor) {
                        this->*tarefa.campo = tarefa.alvo;
                        return Fim::Termina;
                    }
                    this->*tarefa.campo = inicial + (tarefa.alvo - inicial) * suave(decorrido / tarefa.valor);
                    return Fim::Continua;
                case Tipo::Vira:
                    alvoRumo = tarefa.lado;
                    return rumo == alvoRumo ? Fim::SemQuadro : Fim::Continua;
                case Tipo::Vai:
                case Tipo::Anda: return caminhar(tarefa);
                case Tipo::Espera:
                    sono = tarefa.dorme && decorrido < tarefa.valor && !mudou();
                    if (decorrido >= tarefa.valor || mudou()) return Fim::SemQuadro;
                    decorrido += dt;
                    return Fim::Continua;
                case Tipo::Gesto:
                    if (decorrido >= tarefa.valor) return Fim::SemQuadro;
                    gesticular(tarefa.gesto, decorrido);
                    decorrido += dt;
                    return Fim::Continua;
                case Tipo::Pousa: return passaro.voando && (ciclo || !mudou()) ? Fim::Continua : Fim::SemQuadro;
                case Tipo::Volta: return correr();
            }
            return Fim::SemQuadro;
        }

        void comecarCiclo() {
            ciclo = true;
            tempo = 0;
            pilha.contarVez(atual);
        }

        void decidir() {
            if (etapa == etapaFim) {
                atual = pilha.proxima(iniciado ? atual : Item::Livre);
                iniciado = true;
                etapa = 0;
                ciclo = false;
                tempo = 0;
                pilha.iniciarCena();
            }
            switch (atual) {
                case Item::Sd: cenaSd(); break;
                case Item::Relogio: cenaRelogio(); break;
                case Item::Bluetooth: cenaBluetooth(); break;
                case Item::Wifi: cenaWifi(); break;
                case Item::Baixa: cenaBaixa(); break;
                case Item::Carregando: cenaCarregando(); break;
                case Item::Livre: cenaLivre(); break;
            }
        }

        // Nas cenas, etapa 0 entra, 1 prepara a pose, 2 repete o ciclo.
        void cenaSd() {
            if (etapa == 0) {
                vai(62, 28, 0, 1);
                etapa = 1;
                return;
            }
            if (etapa == 1) {
                if (mudou()) { etapa = etapaFim; return; }
                comecarCiclo();
                etapa = 2;
            } else if (mudou()) {
                if (cava > 0) { anima(&Motor::cava, 0, 0.3f); anima(&Motor::arco, 0, 0.3f); }
                anima(&Motor::farejo, 0, 0.3f);
                if (deitar > 0) anima(&Motor::deitar, 0, 0.6f);
                etapa = etapaFim;
                return;
            }
            if (operando) {
                if (deitar > 0) { anima(&Motor::farejo, 0, 0.3f); anima(&Motor::deitar, 0, 0.6f); }
                if (cava < 1) {
                    anima(&Motor::farejo, 0.8f, 0.3f);
                    anima(&Motor::arco, 0.55f, 0.3f);
                    anima(&Motor::cava, 1, 0.3f);
                }
                gesto(Gesto::Nenhum, 2);
            } else {
                if (cava > 0) {
                    anima(&Motor::cava, 0, 0.3f);
                    anima(&Motor::arco, 0, 0.3f);
                    anima(&Motor::farejo, 0, 0.3f);
                }
                if (deitar < 1) anima(&Motor::deitar, 1, 0.7f);
                gesto(Gesto::Roer, 2);
            }
        }

        void cenaRelogio() {
            if (etapa == 0) {
                x0 = x;
                bola0 = bola.x;
                prof0 = prof;
                bolaProf0 = bola.prof;
                percurso = 0;
                bola.solta = false;
                incluir(Tipo::Volta);
                etapa = 1;
                return;
            }
            bola.solta = true;
            anima(&Motor::andando, 0, 0.15f);
            etapa = etapaFim;
        }

        void cenaBluetooth() {
            if (etapa == 0) {
                chamar(79, linhaChao + 2);
                vai(46, 24, 1, 1);
                incluir(Tipo::Pousa);
                etapa = 1;
                return;
            }
            if (mudou()) {
                passaro.chamado = false;
                if (alegria > 0) anima(&Motor::alegria, 0, 0.3f);
                etapa = etapaFim;
                return;
            }
            if (etapa == 1) {
                comecarCiclo();
                etapa = 2;
            }
            anima(&Motor::arco, 1, 0.4f);
            gesto(Gesto::Ciscar, 1.6f);
            anima(&Motor::arco, 0, 0.25f);
            gesto(Gesto::Pular, 1.7f);
            gesto(Gesto::Baixar, 0.5f);
            incluir(Tipo::Pousa);
        }

        void cenaWifi() {
            if (etapa == 0) {
                vai(62, 24, 0, -1);
                etapa = 1;
                return;
            }
            if (etapa == 1) {
                if (mudou()) { etapa = etapaFim; return; }
                anima(&Motor::sentar, 1, 0.6f);
                etapa = 2;
                return;
            }
            if (!ciclo) comecarCiclo();
            else if (mudou()) {
                anima(&Motor::orelhas, 0, 0.3f);
                anima(&Motor::olharAlto, 0, 0.3f);
                anima(&Motor::sentar, 0, 0.6f);
                etapa = etapaFim;
                return;
            }
            gesto(Gesto::Escutar, 4);
        }

        void cenaBaixa() {
            if (etapa == 0) {
                vai(78, 14, poteProf, -1);
                etapa = 1;
                return;
            }
            if (etapa == 1) {
                if (mudou()) { etapa = etapaFim; return; }
                anima(&Motor::deitar, 1, 0.9f);
                etapa = 2;
                return;
            }
            if (!ciclo) {
                cansado = true;
                comecarCiclo();
            } else if (mudou()) {
                cansado = false;
                anima(&Motor::farejo, 0, 0.4f);
                anima(&Motor::deitar, 0, 0.8f);
                etapa = etapaFim;
                return;
            }
            gesto(Gesto::Suspirar, 4);
        }

        void cenaCarregando() {
            if (etapa == 0) {
                vai(68, 28, poteProf - 0.5f, -1);
                etapa = 1;
                return;
            }
            if (etapa == 1) {
                if (mudou()) { etapa = etapaFim; return; }
                anima(&Motor::farejo, 0.92f, 0.5f);
                etapa = 2;
                return;
            }
            if (!ciclo) comecarCiclo();
            else if (mudou()) {
                anima(&Motor::farejo, 0, 0.5f);
                anima(&Motor::alegria, 0, 0.3f);
                etapa = etapaFim;
                return;
            }
            gesto(Gesto::Comer, 2.4f);
        }

        void cenaLivre() {
            if (etapa == 0) {
                comecarCiclo();
                ultima = 255;
                etapa = 1;
            }
            if (mudou()) { etapa = etapaFim; return; }
            // Sorteia entre as quatro ações, sem repetir a anterior.
            uint8_t acao = uint8_t(sorteio() * (ultima > 3 ? 4 : 3));
            if (ultima <= 3 && acao >= ultima) ++acao;
            ultima = acao;
            switch (acao) {
                case 0: { // Passear
                    const float destino = (x < 60 ? 66 : 34) + sorteio() * 18;
                    alvoProf = -5 + sorteio() * 8;
                    anda(destino, 12);
                    break;
                }
                case 1: // Farejar
                    anima(&Motor::farejo, 1, 0.5f);
                    espera(2.4f);
                    anima(&Motor::farejo, 0, 0.4f);
                    break;
                case 2: // Olhar para o outro lado
                    espera(0.8f);
                    vira(alvoRumo < 0 ? 1 : -1);
                    espera(1.4f);
                    break;
                default: // Cochilar
                    anima(&Motor::deitar, 1, 0.8f);
                    anima(&Motor::farejo, 0.55f, 0.5f);
                    espera(6, true);
                    anima(&Motor::farejo, 0, 0.3f);
                    anima(&Motor::deitar, 0, 0.6f);
            }
            espera(0.5f);
        }

        void chamar(float alvoX, float alvoY) {
            passaro.alvoX = alvoX;
            passaro.alvoY = alvoY;
            passaro.chamado = passaro.voando = true;
        }

        void moverPassaro() {
            auto& p = passaro;
            const bool pousado = pilha.ativa(Item::Bluetooth);
            const float ax = p.chamado ? p.alvoX : pousado ? telhadoX : 128;
            const float ay = p.chamado ? p.alvoY : pousado ? telhadoY : 14;
            const float dx = ax - p.x, dy = ay - p.y, d = sqrtf(dx * dx + dy * dy);
            p.voando = d > 0.3f;
            if (!p.voando) {
                p.vel = 0;
                if (p.chamado) p.lado = -1;
                return;
            }
            p.vel = fminf(rumoA(p.vel, 42, 80 * dt), fminf(sqrtf(120 * d), d / dt));
            p.x += dx / d * p.vel * dt;
            p.y += dy / d * p.vel * dt;
            if (fabsf(dx) > 4) p.lado = dx < 0 ? -1 : 1;
        }

        // O objeto fica no cenário enquanto o item está ativo ou termina a cena.
        void moverObjetos() {
            const float ritmo = 2.5f * dt;
            osso = rumoA(osso, presente(Item::Sd), ritmo);
            enterrado = rumoA(enterrado, cava > 0, ritmo);
            antena = rumoA(antena, presente(Item::Wifi), ritmo);
            pote = rumoA(pote, presente(Item::Baixa) || presente(Item::Carregando), ritmo);
            racao = rumoA(racao, presente(Item::Carregando), 1.5f * dt);
            moverPassaro();
            if (!bola.solta) return;
            const float parada = 60 - 46 * cosf(volta * 0.07f);
            bola.x = rumoA(bola.x, presente(Item::Relogio) ? parada : -8, 30 * dt);
            bola.y = 0;
            bola.prof = rumoA(bola.prof, 2, 5 * dt);
        }
    };
}
