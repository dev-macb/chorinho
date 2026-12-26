# Atualização parcial

Redesenhar a tela inteira causa cintilação e ocupa o barramento do display. Cada tela atualiza a menor região que mudou:

| Tela | Região atualizada |
|---|---|
| Listas e ajustes | Linha anterior, linha selecionada e rodapé |
| Confirmação | Faixa dos dois botões |
| Data e hora | Hora ou data, ambas na troca de grupo, e mensagem quando muda |
| Áudio em reprodução | Contador e barra de progresso |
| Editor de nomes | Campo e mensagem de validação |
| Prévia em movimento | Linha antiga e nova dentro da página |
| Diagnóstico | Blocos alterados, teclas pressionadas ou soltas e contador |

## Seleção em listas

Calcule `Linhas::mudanca(antes, atual)`. Se a janela visível mudou, o resultado pede o desenho completo. Caso contrário, use `atualizarLinhas` e filtre os itens com `linhas.inclui(i - inicio)`.

A função interrompe a rolagem anterior, limpa as linhas afetadas e o rodapé e chama o desenho dentro de uma transação. O cabeçalho e o indicador de posição permanecem na tela. Na lista paginada do SD, use os índices locais somente dentro da mesma página.

## Valores periódicos

Guarde os valores exibidos e compare a representação visível. A barra de bateria tem 16 pixels, por exemplo, e vários níveis correspondem à mesma largura. Uma leitura inválida precisa de um contorno próprio.

No gravador, `painel(true)` recompõe o espectro e o tempo após a limpeza. Nas atualizações seguintes, `Desenho::atualizarBarra` pinta apenas a diferença de altura e a marca de cada barra. O contador só muda a cada segundo gravado.

## Texto deslizante

`Rolagem::Rotulo` calcula o deslocamento pelo tempo decorrido. Ele espera 1.200 ms no início e no fim e avança um pixel a cada `passoMs` do perfil.

Meça a largura com a fonte ativa ao preparar o rótulo e repita a preparação quando o conteúdo, a fonte ou a área mudar. O método `mudou` indica quando desenhar. O primeiro quadro é obrigatório mesmo que o texto caiba.

## Validação

Os testes de desenho reconstroem os mapas de bits e comparam todas as transições entre alturas de 0 a 46 com um desenho completo. No aparelho, confira:

- **Listas:** mova o foco de um nome longo para outro curto e atravesse o limite de quatro linhas.
- **Cabeçalho:** retorne do submenu e do bloqueio, espere a virada do minuto e conecte a carga.
- **Gravador:** alterne entre silêncio e som, pause e retome. As barras devem sumir sem rastros e o tempo deve parar na pausa.
- **Data:** com o dia 31 selecionado, altere janeiro para fevereiro.
- **Confirmações:** alterne o foco em excluir e formatar e saia com Esc. Teste nomes longos em colar e excluir.
- **Outros:** acompanhe o avanço de uma faixa e pressione várias teclas ao mesmo tempo no diagnóstico.
