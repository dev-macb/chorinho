# Explorador

O explorador atende quatro fluxos com o mesmo controlador: arquivos, áudio, scripts e formatação do cartão.

| Arquivo | Responsabilidade |
|---|---|
| [NavegacaoExplorador.h](../../include/core/armazenamento/NavegacaoExplorador.h) | Decide o destino de cada ação |
| [Explorador.cpp](../../src/ui/telas/explorador/Explorador.cpp) | Mantém a tela atual e executa os comandos |
| [VistaExplorador.cpp](../../src/ui/telas/explorador/VistaExplorador.cpp) | Desenha a partir de referências constantes |
| [Visualizador.cpp](../../src/ui/telas/explorador/Visualizador.cpp) | Prévia de texto e imagem e simulação |

## Navegação

Três funções recebem o estado e devolvem um comando, sem acessar o cartão ou a tela:

- `navegarLista` atende a lista de arquivos.
- `navegarPrevia` atende o visualizador.
- `navegarTela` atende as telas de informação e reprodução.

Dentro da página, mover o foco só altera um índice. Atravessar a borda da página exige ler o cartão. O retorno depende do modo: na raiz do cartão, mostra o resumo. Na raiz de áudio e na lista de scripts, fecha o explorador. Dentro de uma subpasta, restaura a seleção da pasta anterior.

Para acrescentar um destino, teste primeiro a decisão em `tests/native/test_navegacao/test_explorador.h` e implemente o efeito em `Explorador.cpp`.

## Operações em segundo plano

`iniciarLeitura` recebe a operação e a tela de destino. Só uma operação roda por vez. Ao terminar, `concluirLeitura` abre o destino ou desvia para um aviso. Um conflito de nome ao colar, por exemplo, abre o editor com o nome atual.

| Operação | Indicador | Esc |
|---|---|---|
| Leitura | Após 120 ms | Sai quando a leitura terminar |
| Montagem | Imediato, pelo tempo mínimo `leituraMs` | Sai quando a montagem terminar |
| Transferência | Imediato, com progresso | Cancela até a finalização |
| Salvar nome e excluir | Após 120 ms | Ignorado |
| Formatar | Imediato | Ignorado |

Esc em uma leitura apenas registra a saída. Os recursos só são liberados depois que a tarefa publica o resultado.

## Prévia

[Leitor.h](../../include/core/armazenamento/Leitor.h) reconhece os formatos pela extensão.

**Texto.** Cada página tem 7 linhas por 37 colunas. Só a página atual fica na memória, junto com a posição inicial de até 256 páginas, o que permite voltar sem percorrer o arquivo desde o começo. Caracteres de três ou quatro bytes ocupam duas colunas. A marca BOM é ignorada, e um texto que não seja UTF-8 válido é recusado.

**Imagem.** O arquivo tem limite de 2 MiB e é decodificado em um sprite de 224 × 96 pixels em 8 bits, cerca de 21 KB. O cabeçalho BMP é conferido antes, com limite de 1.024 × 2.048 pixels, porque o decodificador reserva uma linha inteira na pilha da tarefa.

## Simulação de scripts

**BadUSB** e **BadBLE** são simulações visuais. A lista mostra arquivos `.txt`, `.duck` e `.ducky` de `/scripts`. O firmware destaca uma linha de tela a cada 900 ms e carrega a página seguinte ao chegar ao fim da atual. Não interpreta os comandos e não envia teclas, cliques ou pacotes.

**SpamBLE** não tem implementação.
