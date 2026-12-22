#pragma once
#include <cmath>
#include <stdint.h>

namespace Passeio {
    constexpr uint32_t periodo = 64000;
    constexpr float volta = 6.2831853f;

    struct Parada { int x, y, caminhada; };
    constexpr Parada rota[] = {
        {37, 50, 4100}, {75, 60, 2800}, {82, 45, 5100}, {36, 47, 4600},
        {82, 53, 3200}, {61, 44, 3600}, {37, 60, 5200}, {82, 50, 5200}
    };

    inline float suave(float v) {
        return v < 0 ? 0 : v > 1 ? 1 : v*v*(3 - 2*v);
    }

    struct Pose {
        float x, y, rumo, fase, andando, farejo, abano, tempo;
        bool piscar;
    };

    inline Pose pose(uint32_t ms) {
        ms %= periodo;
        const unsigned i = ms / 8000;
        const auto a = rota[i];
        const auto b = rota[(i+1) % 8];
        const auto c = rota[(i+2) % 8];
        const float t = (ms % 8000) * 0.001f;
        const float tempo = ms * 0.001f;
        const float duracao = a.caminhada * 0.001f;
        const float u = t / duracao;
        // Aceleração curta nas pontas, passada uniforme no meio do trecho.
        const float p = u >= 1 ? 1 : u < 0.1f ? u*u/0.18f :
                        u > 0.9f ? 1-(1-u)*(1-u)/0.18f : (u-0.05f)/0.9f;
        const float andando = suave(u*10) * suave((1-u)*10);
        const float pausa = (t-duracao)/(8-duracao);
        const float sentido = b.x > a.x ? 1 : -1;
        const bool virar = (c.x > b.x) != (b.x > a.x);
        const float rumo = sentido * (virar ? 1-2*suave((t-7.10f)/0.86f) : 1);
        const float dx = b.x-a.x, dy = b.y-a.y;
        const float distancia = sqrtf(dx*dx+dy*dy);
        const float fase = volta * distancia*p/14;
        const float curva = (i%2 ? 1 : -1)*2.5f*sinf(p*volta);
        float farejo = suave((pausa+0.09f)*5)*suave((0.72f-pausa)*6);
        if (i == 1 || i == 5) farejo += 0.67f*andando*sinf(p*volta/2);
        if (i == 3) farejo *= 0.25f;
        const float abano = sinf(volta*tempo*1.625f + 0.8f*sinf(volta*tempo/4));
        const float piscar = fmodf(tempo, 4);
        return {a.x+dx*p, a.y+dy*p+curva, rumo, fase, andando, farejo,
                abano, tempo, piscar > 2.2f && piscar < 2.36f};
    }
}
