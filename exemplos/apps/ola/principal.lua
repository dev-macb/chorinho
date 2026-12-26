local valor = 1

function tecla(nome)
  if nome == "enter" then
    valor = math.random(6)
  end
end

function desenhar()
  tela.limpar()
  tela.texto(120, 28, valor, cor.destaque, 4, "centro")
  tela.texto(120, 94, "Enter: sortear   Esc: sair", cor.secundario, 1, "centro")
end
