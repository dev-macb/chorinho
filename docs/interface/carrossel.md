# Carrossel do menu principal

O menu mostra a categoria selecionada ampliada no centro, com as duas vizinhas em cinza. Somente o ícone selecionado é animado.

| Arquivo | Responsabilidade |
|---|---|
| [Carrossel.h](../../include/core/interface/Carrossel.h) | Posição da transição e tempo de cada ícone |
| [IconesCategorias.h](../../src/ui/telas/menu/IconesCategorias.h) | Desenho dos ícones em três cores: fundo, traço e detalhe |
| [Carrossel.cpp](../../src/ui/telas/menu/Carrossel.cpp) | Conversão para as cores do tema e envio à tela |

## Funcionamento

- `desenharPrincipal` recompõe o menu sem transição.
- `navegarPrincipal` troca os nomes e inicia a transição.
- `animarPrincipal` avança a animação a cada volta do loop.

| Estado | Intervalo | Região redesenhada |
|---|---|---|
| Parado | 66 ms | Ícone central |
| Em transição, por 240 ms | 33 ms | Faixa dos ícones e paginação |

A transição desacelera no fim, em uma curva cúbica. Uma nova tecla durante o movimento parte da posição atual. A posição pode passar dos limites da lista para que a volta circular siga o mesmo sentido.

## Regras para os ícones

Cada desenho recebe a fase do ciclo e a força da animação.

- Com força zero, o ícone deve ficar em repouso, igual em qualquer fase.
- A última fase deve emendar com a primeira.
- O ícone selecionado deve caber em 35 pontos para cada lado do centro. Acima disso, o redesenho apagaria as setas.
