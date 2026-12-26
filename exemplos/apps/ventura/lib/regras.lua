-- Regras do jogo, sem desenho nem som.
local regras = {
  lados = {4, 6, 8, 10, 12, 20},
  maxDados = 6
}

local function iguaisAte(valores, n)
  for i = 2, n do
    if valores[i] ~= valores[1] then return false end
  end
  return true
end

function regras.nome(quantos, lados) return quantos .. "D" .. lados end

function regras.sortear(quantos, lados)
  local valores = {}
  for i = 1, quantos do valores[i] = math.random(lados) end
  return valores
end

-- O último dado ainda pode completar um evento especial?
function regras.suspense(valores, lados)
  local antes = #valores - 1
  if antes < 1 or not iguaisAte(valores, antes) then return false end
  return antes >= 2 or valores[1] == lados
end

-- Devolve a soma, o aviso (ou nil) e se há festa.
function regras.avaliar(valores, lados)
  local n, total = #valores, 0
  for i = 1, n do total = total + valores[i] end
  local maximo = total == n * lados
  local iguais = n >= 2 and iguaisAte(valores, n)
  local aviso = maximo and "Máximo!" or iguais and "Todos iguais!" or nil
  return total, aviso, (maximo and n >= 2) or (iguais and n >= 3)
end

return regras
