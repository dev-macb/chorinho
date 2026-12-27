-- Ventura: sorteador de dados e moedas. O resultado sai no início e a animação só o revela.
local regras = require("regras")
local dados = require("dados")

local floor, sin, cos, abs, pi = math.floor, math.sin, math.cos, math.abs, math.pi
local min, max, random = math.min, math.max, math.random

local ROLANDO, INTERVALO, SUSPENSE, FESTA = 0.7, 0.25, 0.7, 1.8
local SOMBRA = cor.rgb(4, 6, 10)
local CONFETE = {cor.destaque, cor.titulo, cor.ativo, cor.perigo, cor.rgb(184, 140, 255), cor.texto}

local estado, anterior = "pronto", "pronto" -- pronto, rolando, resultado ou historico
local quantos, tipo = 3, 3 -- três D6
local tempo, relogio, parado = 0, 0, 0      -- desde a rolagem, desde a abertura e desde o resultado
local mesa, valores = {}, {}
local total, aviso, festa, tenso = 0, nil, false, false
local recordes, historico = {}, {}
local confetes, caindo = {}, false
local notas, espera = {}, 0
local mudou = false -- quantidade ou tipo ainda não salvos

local function r(v) return floor(v + 0.5) end
local function lados() return regras.lados[tipo] end
local function moedas() return lados() == 2 end
local function sorte() return random() end -- decimal de 0 a 1

-- ---------- Som ----------

local function tocar(...)
  notas, espera = {...}, 0
end

local function tocarNotas(dt)
  if #notas == 0 then return end
  espera = espera - dt
  if espera <= 0 then
    som.tom(table.remove(notas, 1), 80)
    espera = 0.09
  end
end

-- ---------- Dados salvos ----------

local function salvar()
  salvos.gravar({versao = 2, quantos = quantos, lados = lados(), recordes = recordes})
  mudou = false
end

local function inteiro(v, menor, maior)
  return math.type(v) == "integer" and v >= menor and v <= maior
end

-- Um valor estranho é ignorado, e o jogo continua com o padrão.
local function carregar()
  local s = salvos.ler()
  if type(s) ~= "table" or (s.versao ~= 1 and s.versao ~= 2) then return end
  if inteiro(s.quantos, 1, regras.maxDados) then quantos = s.quantos end
  -- A versão 1 guardava a posição do tipo, quando a lista começava no D4.
  local salvo = s.lados
  if s.versao == 1 then salvo = inteiro(s.tipo, 1, 6) and regras.lados[s.tipo + 1] or nil end
  for i, l in ipairs(regras.lados) do
    if l == salvo then tipo = i end
  end
  if type(s.recordes) ~= "table" then return end
  for n = 1, regras.maxDados do
    for _, l in ipairs(regras.lados) do
      local nome = regras.nome(n, l)
      if inteiro(s.recordes[nome], n, n * l) then recordes[nome] = s.recordes[nome] end
    end
  end
end

-- ---------- Mesa ----------

local function posicionar(d, i)
  if quantos <= 3 then
    d.x, d.y, d.lado = 120 + (i - (quantos + 1) / 2) * 60, 44, 44
    return
  end
  local cima = (quantos + 1) // 2
  local naLinha, coluna, linha = cima, i, 0
  if i > cima then naLinha, coluna, linha = quantos - cima, i - cima, 1 end
  d.x, d.y, d.lado = 74 + (coluna - (naLinha + 1) / 2) * 46, 25 + linha * 48, 36
end

-- Os dados a partir de "novo" aparecem crescendo.
local function preparar(novo)
  estado, aviso, festa, caindo = "pronto", nil, false, false
  for i = 1, quantos do
    local d = mesa[i] or {}
    mesa[i] = d
    posicionar(d, i)
    d.px, d.h, d.angulo, d.amassar = d.x, 0, 0, 0
    d.face, d.parado, d.tranco = lados(), true, 1
    d.nasce = i >= novo and 0 or 1
  end
end

local function pousar(d, i)
  d.parado, d.face, d.px, d.h, d.angulo, d.amassar, d.tranco = true, valores[i], d.x, 0, 0, 0, 0
end

local function soltarConfetes()
  caindo = true
  for i = 1, 24 do
    local c = confetes[i] or {}
    confetes[i] = c
    local direita = i % 2 == 0
    c.x, c.y = direita and 236 or 4, 70
    c.vx = (direita and -1 or 1) * (30 + sorte() * 130)
    c.vy = -110 - sorte() * 90
    c.cor, c.fase = CONFETE[i % #CONFETE + 1], sorte() * 6
  end
end

local function concluir()
  local nome = regras.nome(quantos, lados())
  estado, parado = "resultado", 0
  total, aviso, festa = regras.avaliar(valores, lados())
  local recorde = recordes[nome]
  if not moedas() and (not recorde or total > recorde) then
    recordes[nome] = total
    if recorde and not aviso then aviso = "Novo recorde!" end
    salvar()
  end
  table.insert(historico, 1, nome .. ": " .. (moedas() and regras.caras(quantos, total) or total))
  historico[11] = nil
  if festa then
    soltarConfetes()
    tocar(523, 659, 784, 1047)
  elseif aviso then
    tocar(784, 1047)
  end
end

local function rolar()
  preparar(quantos + 1)
  valores = regras.sortear(quantos, lados())
  tenso = regras.suspense(valores, lados())
  estado, tempo = "rolando", 0
  for i = 1, quantos do
    local d = mesa[i]
    d.parado, d.troca, d.face = false, 0, random(lados())
    d.fim = ROLANDO + INTERVALO * i + (tenso and i == quantos and SUSPENSE or 0)
    d.voltas = 2 + sorte() * 1.5
    if moedas() then
      -- A moeda já nasce com o resultado: o giro termina nele.
      d.face, d.voltas, d.virada = valores[i], d.voltas * 2.5, false
    end
    d.quiques = 3 + floor(d.fim * 1.4)
    d.saida = -34 - sorte() * 12 - (i - 1) * 14
    d.px = d.saida
  end
end

local function adiantar()
  for i = 1, quantos do
    if not mesa[i].parado then pousar(mesa[i], i) end
  end
  som.tom(160, 60)
  concluir()
end

-- ---------- Animação ----------

local function moverDado(d, i)
  local p = tempo / d.fim
  if p >= 1 then
    pousar(d, i)
    som.tom(145 + i * 25, 55)
    return false
  end
  local chega = min(1, tempo / (ROLANDO + (i - 1) * .08))
  local onda = abs(cos(p * d.quiques * pi))
  d.px = d.saida + (d.x - d.saida) * (1 - (1 - chega) ^ 2)
  -- Altura e giro zeram no fim: o dado pousa no lugar sem salto.
  d.h = (quantos > 3 and 20 or 34) * (1 - p) ^ 1.3 * onda
  d.angulo = -d.voltas * pi * 2 * (1 - p) ^ 2
  d.amassar = onda < .22 and p < .85 and .16 * (1 - onda / .22) or 0
  return p
end

local function animarRolagem(dt)
  local tique, faltam = false, 0
  tempo = tempo + dt
  for i = 1, quantos do
    local d = mesa[i]
    if not d.parado then
      local p = moverDado(d, i)
      if p then
        faltam = faltam + 1
        d.troca = d.troca + dt
        if moedas() then
          local virada = cos(d.angulo) < 0
          if virada ~= d.virada then d.virada, tique = virada, true end
        elseif d.troca > .05 + .22 * p * p then
          d.troca, tique = 0, true
          -- Sempre uma face diferente da atual.
          d.face = (d.face + random(lados() - 1) - 1) % lados() + 1
        end
      end
    end
  end
  if tique then som.tom(1100 + random(300), 6) end
  if faltam == 0 then concluir() end
end

local function animarConfetes(dt)
  if not caindo then return end
  for i = 1, #confetes do
    local c = confetes[i]
    c.vy = c.vy + 190 * dt
    c.vx = c.vx * (1 - .9 * dt)
    c.x = c.x + c.vx * dt
    c.y = c.y + min(c.vy, 60) * dt
  end
  if parado > 4 then caindo = false end
end

-- ---------- Desenho ----------

local function desenharHistorico()
  tela.texto(120, 2, "Últimas rolagens", cor.titulo, 1, "centro")
  if #historico == 0 then
    tela.texto(120, 48, "Nenhuma rolagem ainda", cor.secundario, 1, "centro")
  end
  for i = 1, #historico do
    tela.texto(i <= 5 and 16 or 128, 20 + (i - 1) % 5 * 15, historico[i], i == 1 and cor.texto or cor.secundario, 1)
  end
  tela.texto(120, 101, "H: voltar", cor.texto, 1, "centro")
end

local function desenharSombras()
  for i = 1, quantos do
    local d = mesa[i]
    local meia = r(d.lado * .46 * (1 - d.h / 60) * d.nasce)
    if meia > 2 then
      tela.retangulo(r(d.px) - meia, r(d.y + d.lado * .5) + 2, meia * 2, 5, SOMBRA, true, 2)
    end
  end
end

local function soFaltaOUltimo()
  if not tenso or mesa[quantos].parado then return false end
  for i = 1, quantos - 1 do
    if not mesa[i].parado then return false end
  end
  return true
end

local function desenharDados()
  local especial = estado == "resultado" and aviso and aviso ~= "Novo recorde!" and parado < FESTA
  local suspense = estado == "rolando" and soFaltaOUltimo()
  for i = 1, quantos do
    local d = mesa[i]
    local y, amassar, escala, brilho = d.y - d.h, d.amassar, 1, nil
    if d.nasce < 1 then escala = d.nasce * (1.35 - .35 * d.nasce) end
    if d.tranco < 1 then
      escala = escala * (1 + .14 * (1 - d.tranco))
      amassar = .1 * sin(d.tranco * pi * 2) * (1 - d.tranco)
    end
    if estado == "pronto" then y = y - max(0, sin(relogio * 3 - (i - 1) * .7)) * 2 end
    if especial then
      brilho = (floor(parado * 8) + i) % 2 == 0 and cor.titulo or cor.texto
      if festa then y = y - abs(sin(parado * 7 - (i - 1) * .5)) * 5 end
    elseif suspense and i == quantos then
      brilho = floor(tempo * 10) % 2 == 0 and dados.pisca or cor.titulo
    end
    dados.desenhar(d.px, y, d.lado, lados(), d.face, d.angulo, amassar, escala, brilho)
  end
end

local function desenharPlacar()
  local lateral = quantos > 3
  local cx, cy = lateral and 193 or 120, lateral and 33 or 86
  local nome = regras.nome(quantos, lados())
  tela.texto(lateral and cx or 8, lateral and 4 or 82, nome, cor.secundario, 1, lateral and "centro" or "esquerda")
  if estado == "resultado" and moedas() and quantos == 1 then
    tela.texto(cx, cy - 12, regras.caras(1, total), cor.texto, 2, "centro")
  elseif estado == "resultado" then
    dados.numero(cx, cy, total, aviso and aviso ~= "Novo recorde!" and cor.titulo or cor.texto, parado < .12 and 4 or 3)
    if aviso then tela.texto(cx, lateral and 46 or 2, aviso, cor.titulo, 1, "centro") end
  elseif estado == "pronto" then
    dados.numero(cx, cy, "?", cor.secundario, 3)
  else
    for i = 0, 2 do
      tela.circulo(cx - 10 + i * 10, r(cy + 2 - max(0, sin(tempo * 10 - i)) * 4), 2, cor.secundario, true)
    end
  end
  if moedas() then
    if estado == "resultado" and quantos > 1 and not (lateral and aviso) then
      tela.texto(lateral and cx or 232, lateral and 50 or 82, total == 1 and "cara" or "caras", cor.secundario, 1,
                 lateral and "centro" or "direita")
    end
  elseif recordes[nome] and not (lateral and estado == "resultado" and aviso) then
    tela.texto(lateral and cx or 232, lateral and 50 or 82, "Recorde " .. recordes[nome], cor.secundario, 1,
               lateral and "centro" or "direita")
  end
end

local function desenharConfetes()
  if not caindo then return end
  for i = 1, #confetes do
    local c = confetes[i]
    local deitado = sin(relogio * 9 + c.fase) > 0
    tela.retangulo(r(c.x), r(c.y), deitado and 3 or 1, deitado and 2 or 4, c.cor, true)
  end
end

-- ---------- Funções chamadas pelo Chorinho ----------

function iniciar()
  carregar()
  preparar(1)
end

function tecla(nome)
  if nome == "h" or nome == "H" then
    if estado == "historico" then estado = anterior
    elseif estado ~= "rolando" then anterior, estado = estado, "historico" end
  elseif estado == "historico" then return
  elseif nome == "enter" or nome == "espaco" then
    if estado == "rolando" then adiantar() else rolar() end
  elseif estado == "rolando" then return
  elseif nome == "esquerda" or nome == "direita" then
    local antes = quantos
    quantos = max(1, min(regras.maxDados, quantos + (nome == "direita" and 1 or -1)))
    if quantos == antes then return end
    preparar(antes + 1)
    mudou = true
    som.tom(500 + quantos * 60, 25)
  elseif nome == "cima" or nome == "baixo" then
    tipo = (tipo - 1 + (nome == "cima" and 1 or -1)) % #regras.lados + 1
    preparar(1)
    mudou = true
    som.tom(360 + tipo * 60, 25)
  end
end

function atualizar(dt)
  tocarNotas(dt)
  if estado == "historico" then return false end
  relogio = relogio + dt
  for i = 1, quantos do
    local d = mesa[i]
    d.nasce, d.tranco = min(1, d.nasce + dt * 6), min(1, d.tranco + dt * 5)
  end
  if estado == "rolando" then
    animarRolagem(dt)
  elseif estado == "resultado" then
    -- Com tudo parado, evita redesenhar à toa.
    if parado > 4.2 then return false end
    parado = parado + dt
    animarConfetes(dt)
  end
  return true
end

function desenhar()
  tela.limpar(cor.fundo)
  if estado == "historico" then return desenharHistorico() end
  desenharSombras()
  desenharDados()
  desenharPlacar()
  desenharConfetes()
  local dica = moedas() and "Enter: lançar  < > moedas  ^ v tipo" or "Enter: rolar  < > dados  ^ v tipo"
  tela.texto(120, 101, estado == "rolando" and "Enter: mostrar" or dica, cor.texto, 1, "centro")
end

function encerrar()
  if mudou then salvar() end
end
