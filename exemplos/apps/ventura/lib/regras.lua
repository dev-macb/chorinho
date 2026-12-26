-- Regras do jogo, sem desenho nem som.
-- O dado de dois lados é a moeda: 1 é coroa e 2 é cara.
local regras = {
  lados = {2, 4, 6, 8, 10, 12, 20},
  maxDados = 6
}

local function iguaisAte(valores, n)
  for i = 2, n do
    if valores[i] ~= valores[1] then return false end
  end
  return true
end

function regras.nome(quantos, lados)
  if lados == 2 then return quantos .. (quantos == 1 and " moeda" or " moedas") end
  return quantos .. "D" .. lados
end

-- Texto do resultado das moedas, a partir do número de caras.
function regras.caras(quantos, total)
  if quantos == 1 then return total == 1 and "Cara" or "Coroa" end
  return total .. (total == 1 and " cara" or " caras")
end

function regras.sortear(quantos, lados)
  local valores = {}
  for i = 1, quantos do valores[i] = math.random(lados) end
  return valores
end

-- O último dado ainda pode completar um evento especial?
function regras.suspense(valores, lados)
  local antes = #valores - 1
  if antes < 1 or not iguaisAte(valores, antes) then return false end
  -- Com moedas, a repetição é comum e só vale a partir da quarta.
  if lados == 2 then return antes >= 3 end
  return antes >= 2 or valores[1] == lados
end

-- Devolve a soma, ou o número de caras, o aviso (ou nil) e se há festa.
function regras.avaliar(valores, lados)
  local n, total = #valores, 0
  for i = 1, n do total = total + valores[i] end
  if lados == 2 then
    local aviso = n >= 3 and iguaisAte(valores, n) and (valores[1] == 2 and "Só caras!" or "Só coroas!") or nil
    return total - n, aviso, aviso ~= nil and n >= 4
  end
  local maximo = total == n * lados
  local iguais = n >= 2 and iguaisAte(valores, n)
  local aviso = maximo and "Máximo!" or iguais and "Todos iguais!" or nil
  return total, aviso, (maximo and n >= 2) or (iguais and n >= 3)
end

return regras
