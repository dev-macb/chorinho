-- Contas da chave em tamanho real, sem desenho. "k" é a escala, em pixels por milímetro.
local C = {ombro = 4, base = 113, largura = 240}

local floor, abs, max, min = math.floor, math.abs, math.max, math.min
local MM_POR_PONTO = 1.14 * 25.4 / math.sqrt(240 * 240 + 135 * 135) -- tela de 1,14 polegada

local function inteiro(v, menor, maior)
  return math.type(v) == "integer" and v >= menor and v <= maior
end
C.inteiro = inteiro

-- Cada ponto do ajuste vale 0,5%.
function C.escala(ajuste) return (1 + ajuste / 200) / MM_POR_PONTO end

function C.topo(f, k) return C.base - floor(f.altura * k + 0.5) end

-- "avanco" é quantos cortes a chave já deslizou para fora da tela.
function C.centro(f, k, i, avanco)
  return C.ombro + (f.primeiro + (i - 1 - avanco) * f.distancia) * k
end

local function margem(f, k) return f.largura / 2 * k + 3 end

function C.cabe(f, k, i, avanco)
  local x, m = C.centro(f, k, i, avanco), margem(f, k)
  return x - m >= C.ombro and x + m < C.largura
end

-- Menor mudança que mostra o corte, sempre de dois em dois para sobrar corte medido como guia.
function C.avancar(f, k, i, avanco)
  local m = margem(f, k)
  while avanco > 0 and C.centro(f, k, i, avanco) - m < C.ombro do avanco = avanco - 2 end
  while C.centro(f, k, i, avanco) + m >= C.largura do avanco = avanco + 2 end
  return avanco
end

-- Profundidade em pixels na coluna x. Vale o corte mais fundo, com rampas de 45 graus.
function C.profundidade(f, k, cortes, x, avanco)
  local fundo, meia = 0, f.largura / 2 * k
  for i, c in ipairs(cortes) do
    local d = (c - f.menor) * f.passo * k - max(0, abs(x - C.centro(f, k, i, avanco)) - meia)
    if d > fundo then fundo = d end
  end
  return min(floor(fundo + 0.5), floor(f.altura * k))
end

function C.saltoRaro(f, cortes, i)
  for j = i - 1, i + 1, 2 do
    if cortes[j] and abs(cortes[i] - cortes[j]) > f.salto then return true end
  end
  return false
end

function C.novosCortes(f)
  local cortes = {}
  for i = 1, f.cortes do cortes[i] = f.menor end
  return cortes
end

function C.cortesValidos(f, cortes)
  if type(cortes) ~= "table" or #cortes ~= f.cortes then return false end
  for i = 1, f.cortes do
    if not inteiro(cortes[i], f.menor, f.maior) then return false end
  end
  return true
end

return C
