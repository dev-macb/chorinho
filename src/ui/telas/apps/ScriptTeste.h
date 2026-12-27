#pragma once

// Carga do teste de viabilidade: seis dados que quicam e param um a um, sem pausa entre rolagens.
namespace TesteLua {
    constexpr char scriptDados[] = R"lua(
local LADO, CHAO = 32, 12
local PONTOS = {
  {0,0}, {-1,-1, 1,1}, {-1,-1, 0,0, 1,1}, {-1,-1, 1,-1, -1,1, 1,1},
  {-1,-1, 1,-1, 0,0, -1,1, 1,1}, {-1,-1, 1,-1, -1,0, 1,0, -1,1, 1,1}
}
local dados, t, total, parados = {}, 0, 0, 0

local function rolar()
  t, total, parados = 0, 0, 0
  for i = 1, 6 do
    local d = dados[i] or {}
    dados[i] = d
    d.valor = math.random(6)
    d.face = math.random(6)
    d.alvoX = 14 + ((i - 1) % 3) * 44
    d.alvoY = CHAO + ((i - 1) // 3) * 44
    d.x, d.y, d.vy = -40.0 * i, d.alvoY, -60.0 - 20 * i
    d.troca, d.parado = 0.0, false
    total = total + d.valor
  end
end

function iniciar() rolar() end

function atualizar(dt)
  t = t + dt
  for i = 1, 6 do
    local d = dados[i]
    if not d.parado then
      d.x = d.x + (d.alvoX - d.x) * math.min(1, dt * 7)
      d.vy = d.vy + 420 * dt
      d.y = d.y + d.vy * dt
      if d.y > d.alvoY then d.y, d.vy = d.alvoY, -d.vy * 0.6 end
      d.troca = d.troca + dt
      if d.troca > 0.05 + t * 0.05 then
        d.troca, d.face = 0, math.random(6)
      end
      if t > 0.7 + i * 0.25 then
        d.x, d.y, d.face, d.parado = d.alvoX, d.alvoY, d.valor, true
        parados = parados + 1
        som.tom(180 + i * 40, 40)
      end
    end
  end
  if t > 2.8 then rolar() end
  return true
end

function desenhar()
  tela.limpar()
  for i = 1, 6 do
    local d = dados[i]
    local x, y = d.x // 1, d.y // 1
    tela.retangulo(x, y, LADO, LADO, d.parado and cor.titulo or cor.destaque, true, 5)
    local p = PONTOS[d.face]
    for j = 1, #p, 2 do
      tela.circulo(x + 16 + p[j] * 8, y + 16 + p[j + 1] * 8, 3, cor.fundo, true)
    end
  end
  tela.texto(190, 30, "Total", cor.secundario, 1, "centro")
  tela.texto(190, 48, parados == 6 and total or "...", cor.texto, 3, "centro")
end
)lua";

    // Cada caso precisa devolver o controle ao firmware com um erro.
    struct Caso {
        const char* nome;
        const char* codigo;
    };
    constexpr Caso casos[] = {
        {"laço infinito", "while true do end"},
        {"laço com pcall", "while true do pcall(function() while true do end end) end"},
        {"falta de memória", "local t = {} while true do t[#t + 1] = {#t} end"},
        {"texto gigante", "local s = 'x' while true do s = s .. s end"},
        {"recursão Lua", "local function f() return 1 + f() end f()"},
        {"recursão em C", "local function f() string.gsub('a', 'a', f) end f()"},
        {"recursão com pcall", "local function f() pcall(f) error('x') end f()"},
        {"expressão aninhada", "local s = " "((((((((((((((((((((((((((((((((((((((((" "((((((((((((((((((((((((((((((((((((((((" "1"},
        {"padrão recursivo", "string.find(string.rep('a', 3000), string.rep('a?', 200) .. 'b')"},
    };
    constexpr unsigned totalCasos = sizeof casos / sizeof *casos;
}
