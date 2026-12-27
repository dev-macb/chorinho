-- Desenho dos dados e dos números.
local floor, sin, cos, pi = math.floor, math.sin, math.cos, math.pi
local triangulo, linha, circulo, bitmap = tela.triangulo, tela.linha, tela.circulo, tela.bitmap

local function r(v) return floor(v + 0.5) end

local dados = {}

local DIGITOS = {
  ["0"] = {".###.", "##.##", "##.##", "##.##", "##.##", "##.##", ".###."},
  ["1"] = {"..##.", ".###.", "..##.", "..##.", "..##.", "..##.", ".####"},
  ["2"] = {".###.", "##.##", "...##", "..##.", ".##..", "##...", "#####"},
  ["3"] = {"####.", "...##", "...##", ".###.", "...##", "...##", "####."},
  ["4"] = {"...##", "..###", ".####", "##.##", "#####", "...##", "...##"},
  ["5"] = {"#####", "##...", "####.", "...##", "...##", "##.##", ".###."},
  ["6"] = {".###.", "##...", "##...", "####.", "##.##", "##.##", ".###."},
  ["7"] = {"#####", "...##", "..##.", "..##.", ".##..", ".##..", ".##.."},
  ["8"] = {".###.", "##.##", "##.##", ".###.", "##.##", "##.##", ".###."},
  ["9"] = {".###.", "##.##", "##.##", ".####", "...##", "...##", ".###."},
  ["?"] = {".###.", "##.##", "...##", "..##.", "..##.", ".....", "..##."}
}

function dados.numero(cx, cy, valor, tinta, escala)
  local s = tostring(valor)
  local x, y = cx - (#s * 6 - 1) * escala / 2, r(cy - 3.5 * escala)
  for i = 1, #s do
    bitmap(r(x + (i - 1) * 6 * escala), y, DIGITOS[s:sub(i, i)], tinta, escala)
  end
end

-- Posições dos pontos do D6, em pares x, y.
local PONTOS = {
  {0,0}, {-1,-1, 1,1}, {-1,-1, 0,0, 1,1}, {-1,-1, 1,-1, -1,1, 1,1},
  {-1,-1, 1,-1, 0,0, -1,1, 1,1}, {-1,-1, 1,-1, -1,0, 1,0, -1,1, 1,1}
}

local function regular(n, raio)
  local v = {}
  for i = 0, n - 1 do
    local a = i * 2 * pi / n - pi / 2
    v[#v + 1], v[#v + 2] = raio * cos(a), raio * sin(a)
  end
  return v
end

-- Junta arestas x1, y1, x2, y2 a partir dos índices dos vértices.
local function aresta(lista, a, i, b, j)
  local n = #lista
  lista[n + 1], lista[n + 2] = a[i * 2 + 1], a[i * 2 + 2]
  lista[n + 3], lista[n + 4] = b[j * 2 + 1], b[j * 2 + 2]
end

-- "fora" é o contorno, "dentro" são as arestas e "ny" é a altura do número,
-- tudo em um dado de lado 1 centrado na origem.
local FORMAS = {
  [4] = {ny = .12, dentro = {},
    fora = {0,-.52, .07,-.48, .54,.36, .5,.42, -.5,.42, -.54,.36, -.07,-.48}},
  [6] = {ny = 0, dentro = {},
    fora = {-.38,-.5, .38,-.5, .47,-.47, .5,-.38, .5,.38, .47,.47, .38,.5, -.38,.5, -.47,.47, -.5,.38, -.5,-.38, -.47,-.47}},
  [8] = {ny = .02, dentro = {0,-.56,.5,.26, .5,.26,-.5,.26, -.5,.26,0,-.56},
    fora = {0,-.56, .5,-.26, .5,.26, 0,.56, -.5,.26, -.5,-.26}},
  [10] = {ny = -.02,
    dentro = {0,-.56,.32,.16, .32,.16,0,.32, 0,.32,-.32,.16, -.32,.16,0,-.56, .32,.16,.52,.12, -.32,.16,-.52,.12, 0,.32,0,.56},
    fora = {0,-.56, .52,-.12, .52,.12, 0,.56, -.52,.12, -.52,-.12}}
}
do
  local fora, meio, dentro = regular(10, .54), regular(5, .36), {}
  for i = 0, 4 do
    aresta(dentro, meio, i, meio, (i + 1) % 5)
    aresta(dentro, meio, i, fora, i * 2)
  end
  FORMAS[12] = {ny = .02, fora = fora, dentro = dentro}
  fora, meio, dentro = regular(6, .56), regular(3, .4), {}
  for i = 0, 2 do
    aresta(dentro, meio, i, meio, (i + 1) % 3)
    aresta(dentro, meio, i, fora, i * 2)
    aresta(dentro, meio, i, fora, (i * 2 + 1) % 6)
    aresta(dentro, meio, i, fora, (i * 2 + 5) % 6)
  end
  FORMAS[20] = {ny = .03, fora = fora, dentro = dentro}
end

local CORES = {
  [4] = {cor.ativo, cor.rgb(24, 140, 60)}, [6] = {cor.texto, cor.secundario},
  [8] = {cor.destaque, cor.rgb(24, 104, 156)}, [10] = {cor.rgb(184, 140, 255), cor.rgb(104, 72, 168)},
  [12] = {cor.titulo, cor.rgb(164, 96, 0)}, [20] = {cor.perigo, cor.rgb(148, 24, 32)}
}
dados.pisca = CORES[12][2]

-- Vértices reaproveitados entre os desenhos, para não gerar lixo a cada quadro.
local vx, vy = {}, {}

-- Todos os contornos são convexos: um leque de triângulos os preenche.
local function preencher(n, cx, cy, escala, desce, tinta)
  local x1, y1 = r(cx + vx[1] * escala), r(cy + vy[1] * escala + desce)
  local x2, y2 = r(cx + vx[2] * escala), r(cy + vy[2] * escala + desce)
  for i = 3, n do
    local x3, y3 = r(cx + vx[i] * escala), r(cy + vy[i] * escala + desce)
    triangulo(x1, y1, x2, y2, x3, y3, tinta, true)
    x2, y2 = x3, y3
  end
end

local MOEDA, BORDA = cor.rgb(255, 255, 0), cor.titulo
local FIGURAS = {
  { -- coroa
    "#....#....#",
    "##..###..##",
    "###.###.###",
    "###########",
    "###########",
    ".#########.",
    "...........",
    ".#########."
  },
  { -- cara
    "..##...##..",
    "..##...##..",
    "..##...##..",
    "...........",
    "##.......##",
    ".##.....##.",
    "..#######..",
    "...#####..."
  }
}
local achatada = {}

-- Achata a figura junto com a moeda, repetindo menos linhas.
local function figura(cx, cy, face, altura)
  local linhas = FIGURAS[face]
  local n = r(#linhas * altura)
  if n < 1 then return end
  for i = 1, n do achatada[i] = linhas[floor((i - .5) * #linhas / n) + 1] end
  for i = n + 1, #achatada do achatada[i] = nil end
  bitmap(r(cx) - 11, r(cy) - n, achatada, cor.fundo, 2)
end

-- A moeda gira em torno do eixo horizontal e mostra o outro lado a cada meia volta.
local function moeda(cx, cy, lado, face, angulo, escala, brilho)
  local raio, altura = lado * escala / 2, cos(angulo)
  if altura < 0 then face, altura = 3 - face, -altura end
  local x, y, inteiro = r(cx), r(cy), r(raio)
  if altura > .97 then
    if brilho then
      circulo(x, y + 1, inteiro + 4, brilho, true)
      circulo(x, y + 1, inteiro + 2, cor.fundo, true)
    end
    circulo(x, y + 3, inteiro, BORDA, true)
    circulo(x, y, inteiro, MOEDA, true)
    if inteiro > 6 then circulo(x, y, inteiro - 3, BORDA) end
  else
    for i = 1, 12 do
      local a = i * pi / 6
      vx[i], vy[i] = raio * cos(a), raio * altura * sin(a)
    end
    if brilho then
      preencher(12, cx, cy, 1 + 4 / raio, 1, brilho)
      preencher(12, cx, cy, 1 + 2 / raio, 1, cor.fundo)
    end
    preencher(12, cx, cy, 1, 3, BORDA)
    tela.retangulo(x - inteiro, y, inteiro * 2 + 1, 4, BORDA, true)
    preencher(12, cx, cy, 1, 0, MOEDA)
  end
  if escala > .8 then figura(cx, cy, face, altura) end
end

-- "amassar" positivo achata o dado. "brilho" é a cor do contorno, ou nil.
function dados.desenhar(cx, cy, lado, lados, face, angulo, amassar, escala, brilho)
  local k = lado * escala
  if k < 2 then return end
  if lados == 2 then return moeda(cx, cy, lado, face, angulo, escala, brilho) end
  local forma, cores = FORMAS[lados], CORES[lados]
  local c, s = cos(angulo), sin(angulo)
  local kx, ky = k * (1 + amassar * .5), k * (1 - amassar)
  local fora, n = forma.fora, #forma.fora // 2
  for i = 1, n do
    local x, y = fora[i * 2 - 1], fora[i * 2]
    vx[i], vy[i] = (x * c - y * s) * kx, (x * s + y * c) * ky
  end
  if brilho then
    preencher(n, cx, cy, 1 + 7 / k, 1, brilho)
    preencher(n, cx, cy, 1 + 3 / k, 1, cor.fundo)
  end
  preencher(n, cx, cy, 1, 3, cores[2])
  preencher(n, cx, cy, 1, 0, cores[1])
  local dentro = forma.dentro
  for i = 1, #dentro, 4 do
    local x1, y1, x2, y2 = dentro[i], dentro[i + 1], dentro[i + 2], dentro[i + 3]
    linha(r(cx + (x1 * c - y1 * s) * kx), r(cy + (x1 * s + y1 * c) * ky),
          r(cx + (x2 * c - y2 * s) * kx), r(cy + (x2 * s + y2 * c) * ky), cores[2])
  end
  if lados == 6 then
    local pontos, raio = PONTOS[face], lado > 40 and 4 or 3
    for i = 1, #pontos, 2 do
      local x, y = pontos[i] * .27, pontos[i + 1] * .27
      circulo(r(cx + (x * c - y * s) * kx), r(cy + (x * s + y * c) * ky), raio,
              face == 1 and cor.perigo or cor.fundo, true)
    end
  else
    local pequeno = lado <= 40 and face > 9 and (lados == 10 or lados == 20)
    dados.numero(cx - forma.ny * s * kx, cy + forma.ny * c * ky, face, cor.fundo, pequeno and 1 or 2)
  end
end

return dados
