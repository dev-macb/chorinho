local valor = 0

function iniciar()
  valor = salvos.ler().valor or 0
end

function tecla(nome)
  if nome == "cima" or nome == "enter" then
    valor = valor + 1
  elseif nome == "baixo" then
    valor = valor - 1
  elseif nome == "apagar" then
    valor = 0
  end
end

function desenhar()
  tela.limpar()
  tela.texto(120, 24, valor, cor.destaque, 4, "centro")
  tela.texto(120, 94, "^ v: contar   Apagar: zerar", cor.secundario, 1, "centro")
end

function encerrar()
  salvos.gravar({valor = valor})
end
