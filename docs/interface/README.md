# Interface

A tela tem 240 × 135 pixels e é desenhada diretamente, sem buffer de tela inteira. As telas redesenham só o que mudou.

- [Telas](telas.md): como criar uma tela, encaminhar ações e usar os componentes.
- [Atualização parcial](atualizacao-parcial.md): regiões, rolagem e validação visual.
- [Carrossel](carrossel.md): animação do menu principal.
- [Desempenho](desempenho.md): medição do custo de cada tela.

## Diretrizes visuais

O desenho é original, minimalista e escuro, com alto contraste e texto curto. A seleção deve ser inequívoca. Evite efeitos pesados, valores fictícios e funções indisponíveis com aparência de prontas. Verifique acentos e legibilidade no aparelho.

## Layout

| Região | Posição |
|---|---|
| Cabeçalho: título e status | Linhas 0 a 19 |
| Separador | Linha 20 |
| Conteúdo | A partir da linha 21 |
| Comandos contextuais | Uma linha de texto na borda inferior |

As medidas compartilhadas ficam em [Layout.h](../../src/ui/Layout.h). A margem de 8 pixels deixa 224 pixels úteis. As listas exibem quatro linhas de 22 pixels com passo de 24. O texto começa em `Layout::Lista::texto`, inclusive durante a rolagem. As posições específicas de uma tela ficam junto ao código que a desenha.

## Cores

As cores ficam em `src/ui/Tema.h` no formato RGB565. Os valores hexadecimais são aproximados.

| Elemento | Constante | RGB565 | Cor |
|---|---|---|---|
| Fundo | `fundo` | 0x0882 | #0D1117 |
| Texto | `texto` | 0xE77E | #E6EDF3 |
| Texto secundário | `secundario` | 0x8CB3 | #8B949E |
| Seleção | `destaque` | 0x3DFF | #38BDF8 |
| Título e atenção | `titulo` | 0xFD20 | #FFA600 |
| Dica do rodapé | `dica` | 0xFFFF | #FFFFFF |
| Ativo e sucesso | `ativo` | 0x47EC | #42FF63 |
| Erro e ação destrutiva | `perigo` | 0xF986 | #FF3031 |
| Paisagem do bloqueio | `paisagem` | 0x1AD1 | #19598C |
| Item desabilitado | `desabilitado` | 0x7BEF | #7B7D7B |

## Componentes

| Função ou tipo | Arquivo em `src/ui/componentes` | Uso |
|---|---|---|
| `cabecalho`, `centralizar`, `escrever`, `dica` | `Texto.h` | Título, texto e rodapé. O texto é comprimido na horizontal se passar da largura |
| `linhaLista`, `rolagemLista`, `atualizarLinhas` | `Lista.h` | Opções com ícone, valor e indicador de posição |
| `botaoGrade` | `Grade.h` | Botões em duas colunas |
| `confirmar` | `Confirmacao.h` | Pergunta com **Cancelar** selecionado de início |
| `CampoTexto` | `CampoTexto.h` | Editor de uma linha, com cursor |
| `IndicadorEspera` | `IndicadorEspera.h` | Cachorro animado durante esperas |
| `desenharStatus` | `BarraStatus.h` | Hora, bateria e ícones do cabeçalho |

Para medir um texto antes de desenhar, selecione a fonte com `fonte` e a escala de `Layout::Fonte` correspondente. Os ícones de `Icones.h` são mapas de 8 × 8 ampliados para 16 × 16 nas listas.

## Memória de imagem

| Recurso | Buffer |
|---|---|
| Cachorro animado | Sprite de 48 × 48 |
| Prévia de imagens | Sprite de 224 × 96 em 8 bits |
| Bloqueio | Dois quadros de 120 × 67 em 4 bits |
| Ícones do carrossel | Quadro de 2 bits por ponto |
