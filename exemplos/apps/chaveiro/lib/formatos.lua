-- Formatos de chave com cortes de um lado só. As medidas vêm em polegadas e viram milímetros aqui.
-- Medidas do projeto KeyCopier, https://github.com/zinongli/KeyCopier, sob a licença abaixo.
--
-- MIT License
--
-- Copyright (c) 2024 zinongli
--
-- Permission is hereby granted, free of charge, to any person obtaining a copy
-- of this software and associated documentation files (the "Software"), to deal
-- in the Software without restriction, including without limitation the rights
-- to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
-- copies of the Software, and to permit persons to whom the Software is
-- furnished to do so, subject to the following conditions:
--
-- The above copyright notice and this permission notice shall be included in all
-- copies or substantial portions of the Software.
--
-- THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
-- IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
-- FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
-- AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
-- LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
-- OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
-- SOFTWARE.

local F = {}

local function formato(marca, nome, primeiro, distancia, cortes, largura, altura, passo, menor, maior, salto)
  F[#F + 1] = {
    marca = marca, nome = nome, cortes = cortes, menor = menor, maior = maior, salto = salto,
    primeiro = primeiro * 25.4, distancia = distancia * 25.4, largura = largura * 25.4,
    altura = altura * 25.4, passo = passo * 25.4
  }
end

-- Primeiro corte a partir do ombro, distância entre cortes, quantidade, largura do fundo, altura da lâmina,
-- passo entre profundidades, menor e maior profundidade e maior salto entre vizinhos.
formato("Yale", "Y2", 0.2, 0.165, 6, 0.054, 0.32, 0.019, 0, 9, 9)
formato("Yale", "Y11", 0.124, 0.095, 5, 0.039, 0.246, 0.02, 1, 5, 7)
formato("Schlage", "SC4", 0.231, 0.1562, 6, 0.031, 0.335, 0.015, 0, 9, 7)
formato("Schlage", "Everest 29", 0.231, 0.1562, 7, 0.031, 0.335, 0.0125, 0, 9, 7)
formato("Kwikset", "KW1", 0.247, 0.15, 5, 0.084, 0.329, 0.023, 1, 7, 4)
formato("Weiser", "WR3", 0.237, 0.156, 5, 0.09, 0.315, 0.018, 0, 10, 6)
formato("Master Lock", "M1", 0.185, 0.126, 5, 0.039, 0.276, 0.015, 0, 7, 7)
formato("American", "AM7", 0.157, 0.125, 6, 0.039, 0.283, 0.016, 1, 8, 7)
formato("Arrow", "AR4", 0.265, 0.155, 6, 0.06, 0.312, 0.014, 0, 9, 6)
formato("Sargent", "S22", 0.216, 0.156, 6, 0.063, 0.328, 0.02, 1, 10, 7)
formato("Corbin", "CO88", 0.25, 0.156, 6, 0.047, 0.343, 0.014, 1, 10, 7)
formato("Russwin", "RU45", 0.25, 0.156, 6, 0.053, 0.343, 0.028, 1, 6, 5)
formato("National", "NA25", 0.25, 0.156, 5, 0.039, 0.304, 0.012, 0, 9, 7)
formato("National", "NA12", 0.15, 0.14, 5, 0.039, 0.27, 0.013, 0, 9, 7)
formato("Lockwood", "LW4", 0.245, 0.1562, 5, 0.031, 0.344, 0.014, 0, 9, 9)
formato("Lockwood", "LW5", 0.245, 0.1562, 6, 0.031, 0.344, 0.014, 0, 9, 9)

-- Formato livre: as medidas são inteiros em centésimos de milímetro, menos a quantidade de cortes.
F.campos = {
  {nome = "Cortes", campo = "cortes", passo = 1, menor = 3, maior = 8, padrao = 5},
  {nome = "Primeiro corte", campo = "primeiro", passo = 10, menor = 200, maior = 1200, padrao = 600},
  {nome = "Distância", campo = "distancia", passo = 10, menor = 200, maior = 600, padrao = 400},
  {nome = "Altura da lâmina", campo = "altura", passo = 10, menor = 500, maior = 870, padrao = 800},
  {nome = "Passo", campo = "passo", passo = 5, menor = 20, maior = 120, padrao = 50}
}
F.livre = #F + 1
F[F.livre] = {marca = "Livre", nome = "Livre", largura = 1, menor = 0, maior = 9, salto = 9}

function F.medidasPadrao()
  local m = {}
  for i, c in ipairs(F.campos) do m[i] = c.padrao end
  return m
end

function F.usarMedidas(medidas)
  for i, c in ipairs(F.campos) do
    F[F.livre][c.campo] = c.campo == "cortes" and medidas[i] or medidas[i] / 100
  end
end

F.usarMedidas(F.medidasPadrao())
return F
