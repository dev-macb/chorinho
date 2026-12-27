-- Chaveiro: a chave fica apoiada na tela, e cada corte desce até o desenho coincidir com ela.
local formatos = require("formatos")
local chave = require("chave")

local floor, max, min = math.floor, math.max, math.min
local MAX_CHAVES, MAX_NOME, MAX_AJUSTE = 20, 12, 10
local METAL = cor.rgb(0, 0, 255)
local MENU = {"Voltar", "Formato", "Salvar chave", "Minhas chaves", "Ajustar tela"}

local modo = "medir" -- medir, menu, formatos, livre, salvar, chaves ou ajuste
local indice, cortes, medidas = 1, {}, formatos.medidasPadrao()
local corte, avanco, ajuste, item = 1, 0, 0, 1
local guardadas, nome, digitado = {}, "", ""
local aviso, resta, relogio = nil, 0, 0
local excluir = false -- Apagar já foi pressionado uma vez
local pendente = nil  -- segundos até gravar a leitura em andamento

local function formato() return formatos[indice] end
local function escala() return chave.escala(ajuste) end
local function avisar(texto) aviso, resta = texto, 1.8 end
local function girar(v, passo, n) return (v - 1 + passo) % n + 1 end

local function copiar(lista)
  local nova = {}
  for i, v in ipairs(lista) do nova[i] = v end
  return nova
end

local function usarFormato(i)
  indice, corte, avanco, nome = i, 1, 0, ""
  if i == formatos.livre then formatos.usarMedidas(medidas) end
  cortes = chave.novosCortes(formato())
end

-- ---------- Dados salvos ----------

local function leitura(n)
  return {
    nome = n, formato = formato().nome, cortes = copiar(cortes),
    medidas = indice == formatos.livre and copiar(medidas) or nil
  }
end

local function salvar()
  pendente = nil
  local ok = salvos.gravar({versao = 1, ajuste = ajuste, medidas = medidas, atual = leitura(nome), chaves = guardadas})
  if not ok then avisar("Falha ao salvar") end
  return ok
end

local function mudou() pendente = 2 end

local function medidasValidas(m)
  if type(m) ~= "table" or #m ~= #formatos.campos then return false end
  for i, c in ipairs(formatos.campos) do
    if not chave.inteiro(m[i], c.menor, c.maior) then return false end
  end
  return true
end

local function textoCurto(t)
  local n = type(t) == "string" and utf8.len(t)
  return n and n <= MAX_NOME
end

-- Devolve a posição do formato, ou nil se a leitura salva não puder ser usada.
local function conferir(s)
  if type(s) ~= "table" or not textoCurto(s.nome) then return nil end
  for i, f in ipairs(formatos) do
    if f.nome == s.formato then
      if i == formatos.livre then
        if not medidasValidas(s.medidas) then return nil end
        f = {cortes = s.medidas[1], menor = f.menor, maior = f.maior}
      end
      return chave.cortesValidos(f, s.cortes) and i or nil
    end
  end
end

local function abrirLeitura(s, i)
  if i == formatos.livre then medidas = copiar(s.medidas) end
  usarFormato(i)
  cortes, nome = copiar(s.cortes), s.nome
end

local function carregar()
  local s = salvos.ler()
  if type(s) ~= "table" or s.versao ~= 1 then return end
  if chave.inteiro(s.ajuste, -MAX_AJUSTE, MAX_AJUSTE) then ajuste = s.ajuste end
  if medidasValidas(s.medidas) then medidas = copiar(s.medidas) end
  if type(s.chaves) == "table" then
    for _, c in ipairs(s.chaves) do
      if #guardadas < MAX_CHAVES and conferir(c) and c.nome ~= "" then guardadas[#guardadas + 1] = c end
    end
  end
  local i = conferir(s.atual)
  if i then abrirLeitura(s.atual, i) end
end

-- ---------- Teclas ----------

local function irPara(i)
  corte = max(1, min(#cortes, i))
  local novo = chave.avancar(formato(), escala(), corte, avanco)
  if novo > avanco then
    avisar("< Deslize " .. novo - avanco .. " cortes")
  elseif novo < avanco then
    avisar(novo == 0 and "Volte ao ombro >" or "Volte " .. avanco - novo .. " cortes >")
  end
  avanco = novo
end

local function cortar(valor)
  local f = formato()
  if valor < f.menor or valor > f.maior then
    avisar("Vai de " .. f.menor .. " a " .. f.maior)
    return false
  end
  if cortes[corte] ~= valor then
    cortes[corte] = valor
    mudou()
  end
  som.tom(500 + valor * 40, 25)
  return true
end

local function guardar()
  local novo = digitado:match("^%s*(.-)%s*$")
  modo = "medir"
  if novo == "" then return end
  local posicao = #guardadas + 1
  for i, c in ipairs(guardadas) do
    if c.nome == novo then posicao = i end
  end
  if posicao > MAX_CHAVES then return avisar("Limite de " .. MAX_CHAVES .. " chaves") end
  nome = novo
  guardadas[posicao] = leitura(novo)
  if salvar() then avisar("Salva: " .. novo) end
end

local teclas = {}

function teclas.medir(t)
  if t == "esquerda" then irPara(corte - 1)
  elseif t == "direita" then irPara(corte + 1)
  elseif t == "baixo" then cortar(cortes[corte] + 1)
  elseif t == "cima" then cortar(cortes[corte] - 1)
  elseif t == "apagar" then cortar(formato().menor)
  elseif t == "m" then modo, item = "menu", 1
  elseif t:match("^%d$") then
    if cortar(math.tointeger(tonumber(t))) and corte < #cortes then irPara(corte + 1) end
  end
end

function teclas.menu(t)
  if t == "cima" then item = girar(item, -1, #MENU)
  elseif t == "baixo" then item = girar(item, 1, #MENU)
  elseif t == "m" then modo = "medir"
  elseif t == "enter" then
    if item == 1 then modo = "medir"
    elseif item == 2 then modo, item = "formatos", indice
    elseif item == 3 then modo, digitado, relogio = "salvar", nome, 0
    elseif item == 4 then modo, item, excluir = "chaves", 1, false
    else modo = "ajuste" end
  end
end

function teclas.formatos(t)
  if t == "cima" then item = girar(item, -1, #formatos)
  elseif t == "baixo" then item = girar(item, 1, #formatos)
  elseif t == "m" then modo, item = "menu", 2
  elseif t == "enter" then
    if item ~= indice then
      usarFormato(item)
      mudou()
    end
    modo = "medir"
    if indice == formatos.livre then modo, item = "livre", 1 end
  end
end

function teclas.livre(t)
  if t == "cima" then item = girar(item, -1, #formatos.campos)
  elseif t == "baixo" then item = girar(item, 1, #formatos.campos)
  elseif t == "esquerda" or t == "direita" then
    local c = formatos.campos[item]
    local novo = max(c.menor, min(c.maior, medidas[item] + (t == "direita" and c.passo or -c.passo)))
    if novo == medidas[item] then return end
    medidas[item] = novo
    -- Os cortes já medidos valem enquanto a quantidade for a mesma.
    local antes, antigo = cortes, nome
    usarFormato(formatos.livre)
    if #antes == #cortes then cortes, nome = antes, antigo end
    mudou()
  elseif t == "enter" or t == "m" then modo = "medir" end
end

function teclas.salvar(t, caractere)
  if t == "enter" then guardar()
  elseif t == "apagar" then
    local inicio = utf8.offset(digitado, -1)
    if inicio then digitado = digitado:sub(1, inicio - 1) end
  elseif caractere and caractere ~= "" and utf8.len(digitado) < MAX_NOME then
    digitado = digitado .. caractere
  end
end

function teclas.chaves(t)
  local confirmado = excluir
  excluir = false
  if t == "m" then modo, item = "menu", 4
  elseif #guardadas == 0 then return
  elseif t == "cima" then item = girar(item, -1, #guardadas)
  elseif t == "baixo" then item = girar(item, 1, #guardadas)
  elseif t == "enter" then
    local c = guardadas[item]
    abrirLeitura(c, conferir(c))
    modo = "medir"
    avisar(nome)
    mudou()
  elseif t == "apagar" then
    if confirmado then
      table.remove(guardadas, item)
      item = max(1, min(item, #guardadas))
      salvar()
    else
      excluir = true
    end
  end
end

function teclas.ajuste(t)
  if t == "esquerda" or t == "direita" then
    ajuste = max(-MAX_AJUSTE, min(MAX_AJUSTE, ajuste + (t == "direita" and 1 or -1)))
    mudou()
  elseif t == "enter" or t == "m" then
    modo = "medir"
    irPara(corte)
  end
end

-- ---------- Desenho ----------

local function caixa(x, y, l, a, c) tela.retangulo(x, y, l, a, c, true) end

local function desenharMedir()
  local f, k = formato(), escala()
  local topo, base = chave.topo(f, k), chave.base
  caixa(chave.ombro, topo, chave.largura - chave.ombro, base - topo + 1, METAL)
  for x = chave.ombro, chave.largura - 1 do
    local d = chave.profundidade(f, k, cortes, x, avanco)
    if d > 0 then caixa(x, topo, 1, d, cor.texto) end
  end
  if avanco == 0 then caixa(chave.ombro - 2, topo - 6, 2, base - topo + 7, cor.titulo) end

  tela.texto(4, 0, f.nome, cor.titulo)
  local texto, tinta = "M: menu", cor.secundario
  if aviso then texto, tinta = aviso, cor.destaque
  elseif chave.saltoRaro(f, cortes, corte) then texto, tinta = "Salto raro: confira", cor.titulo
  elseif avanco > 0 then texto = "Ponta" end
  tela.texto(236, 0, texto, tinta, 1, "direita")

  for i, c in ipairs(cortes) do
    if chave.cabe(f, k, i, avanco) then
      local x = floor(chave.centro(f, k, i, avanco) + 0.5)
      if i == corte then
        caixa(x - 9, topo - 14, 19, 13, cor.destaque)
        caixa(x, topo - 1, 1, 1, cor.destaque)
      end
      tela.texto(x, topo - 13, c, i == corte and cor.fundo or cor.texto, 1, "centro")
    end
  end
end

-- "linha(i)" devolve o texto da esquerda e o da direita.
local function lista(total, linha, rodape)
  local inicio = max(0, item - 5)
  for i = inicio + 1, min(total, inicio + 5) do
    local y, atual = 4 + (i - inicio - 1) * 18, i == item
    local esquerda, direita = linha(i)
    if atual then tela.retangulo(6, y, 228, 17, cor.destaque, false, 1) end
    tela.texto(14, y + 3, esquerda, atual and cor.texto or cor.secundario)
    if direita then tela.texto(226, y + 3, direita, atual and cor.destaque or cor.secundario, 1, "direita") end
  end
  tela.texto(120, 100, rodape, cor.texto, 1, "centro")
end

local function decimal(formatoTexto, v) return (formatoTexto:format(v):gsub("%.", ",")) end

local desenhos = {medir = desenharMedir}

function desenhos.menu()
  lista(#MENU, function(i)
    return MENU[i], i == 2 and formato().nome or i == 4 and #guardadas or nil
  end, "^ v escolher  Enter: abrir")
end

function desenhos.formatos()
  lista(#formatos, function(i)
    local f = formatos[i]
    return f.marca, i == formatos.livre and "em mm" or f.nome .. "  " .. f.cortes .. " cortes"
  end, "Enter: usar  M: voltar")
end

function desenhos.livre()
  lista(#formatos.campos, function(i)
    local v = i == 1 and medidas[1] or decimal(i == 5 and "%.2f mm" or "%.1f mm", medidas[i] / 100)
    return formatos.campos[i].nome, i == item and "< " .. v .. " >" or v
  end, "< > mudar  Enter: medir")
end

function desenhos.salvar()
  tela.texto(120, 12, "Nome da chave", cor.secundario, 1, "centro")
  tela.retangulo(40, 34, 160, 22, cor.destaque, false, 1)
  tela.texto(120, 39, digitado .. (relogio % 1 < 0.5 and "_" or " "), cor.texto, 1, "centro")
  tela.texto(120, 68, formato().nome .. " " .. table.concat(cortes, "-"), cor.titulo, 1, "centro")
  tela.texto(120, 100, "Enter: salvar", cor.texto, 1, "centro")
end

function desenhos.chaves()
  if #guardadas == 0 then
    tela.texto(120, 45, "Nenhuma chave salva", cor.secundario, 1, "centro")
    tela.texto(120, 100, "M: voltar", cor.texto, 1, "centro")
    return
  end
  lista(#guardadas, function(i)
    local c = guardadas[i]
    local codigo = c.formato .. " " .. table.concat(c.cortes, "-")
    -- Só o formato de nome longo passa de 22, e as profundidades dele têm um dígito.
    if #codigo > 22 then codigo = c.formato .. " " .. table.concat(c.cortes) end
    return c.nome, codigo
  end, excluir and "Apagar de novo: confirma" or "Enter: abrir  Apagar: excluir")
end

function desenhos.ajuste()
  local l = floor(20 * escala() + 0.5) -- moeda de 10 centavos, com 20 mm
  local x = 120 - l // 2
  caixa(x, 0, l, 114, METAL)
  caixa(x - 1, 0, 1, 114, cor.texto)
  caixa(x + l, 0, 1, 114, cor.texto)
  tela.texto(120, 22, "Moeda de 10 centavos", cor.texto, 1, "centro")
  tela.texto(120, 40, "entre as duas linhas", cor.texto, 1, "centro")
  tela.texto(120, 66, "< " .. decimal("%.1f", ajuste / 2) .. "% >", cor.texto, 1, "centro")
  tela.texto(120, 90, "Enter: pronto", cor.texto, 1, "centro")
end

-- ---------- Ciclo de vida ----------

function iniciar()
  usarFormato(1)
  carregar()
end

function tecla(nomeTecla, caractere)
  if #nomeTecla == 1 then nomeTecla = nomeTecla:lower() end
  aviso = nil
  teclas[modo](nomeTecla, caractere)
end

function atualizar(dt)
  local mudouTela = false
  if pendente then
    pendente = pendente - dt
    if pendente <= 0 then mudouTela = not salvar() end
  end
  if aviso then
    resta = resta - dt
    if resta <= 0 then aviso, mudouTela = nil, true end
  end
  if modo == "salvar" then
    local antes = relogio % 1 < 0.5
    relogio = relogio + dt
    mudouTela = mudouTela or antes ~= (relogio % 1 < 0.5)
  end
  return mudouTela
end

function desenhar()
  tela.limpar()
  desenhos[modo]()
end

function pausar()
  if pendente then salvar() end
end

encerrar = pausar
