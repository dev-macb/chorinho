# Desenvolver apps para o Chorinho

A API 1 é o contrato público para apps Lua do cartão microSD. Você pode escrever, testar e distribuir o app em um repositório próprio. Para executá-lo, use o firmware padrão do Chorinho e copie a pasta do app para `/apps` no microSD. O ambiente `cardputer_lua` é reservado ao ensaio A0.

## Criar o primeiro app

Crie a pasta `ola` e salve os dois arquivos abaixo em UTF-8. O [exemplo completo](../../exemplos/apps/ola) também está disponível no repositório.

**`manifesto.json`**

```json
{
  "api": 1,
  "id": "ola",
  "nome": "Olá, Chorinho",
  "versao": "1.1.0"
}
```

**`principal.lua`**

```lua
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
```

Copie a pasta para `/apps/ola`, abra **Apps → Instalados → Olá, Chorinho** e pressione **Enter**. O app é um contador: cima ou Enter soma, baixo tira e Apagar zera. O firmware chama `desenhar()` depois de cada tecla. `encerrar()` guarda o valor, e `iniciar()` o recupera na próxima abertura. Para experimentar uma mudança, saia com **Esc**, edite `principal.lua` no cartão pelo computador e abra o app novamente. A abertura relê o arquivo. Veja os passos de transferência no [manual](../manual/apps.md#instalar-o-ventura).

## Formato do pacote

```text
/apps/<id>/
├── manifesto.json
├── principal.lua
├── lib/                 módulos Lua opcionais
└── salvos/              criado pelo Chorinho quando o app salva
```

O manifesto é um objeto JSON de até **2 KiB**. Use aspas duplas e os campos abaixo. O leitor rejeita campos desconhecidos na API 1, chaves duplicadas na raiz, bytes nulos, texto malformado e conteúdo após o JSON.

| Campo | Regra |
|---|---|
| `api` | Inteiro obrigatório. Use `1` |
| `id` | Obrigatório, de 1 a 24 caracteres. Letras `a-z`, dígitos e hífen. Começa e termina com letra ou dígito e coincide com o nome da pasta |
| `nome` | Obrigatório, de 1 a 24 caracteres UTF-8 e até 48 bytes |
| `versao` | Obrigatório, três grupos de dígitos separados por ponto, até 15 caracteres |
| `descricao` | Opcional, até 120 caracteres UTF-8 e 240 bytes |

É possível distribuir o app como um ZIP que contenha a pasta `<id>` com os arquivos do pacote. Informe a versão do app e da API no manifesto. Preserve o ID entre versões para que os usuários mantenham os dados salvos. A pasta `recursos/` fica reservada para uma API futura. O catálogo considera pastas imediatamente dentro de `/apps`, ignora arquivos soltos e pastas iniciadas por ponto e mantém até 32 entradas.

## Ciclo de vida

Declare os callbacks como funções globais no código Lua. Apenas `desenhar()` é obrigatório.

| Callback | Quando o firmware chama |
|---|---|
| `iniciar()` | Uma vez por abertura, depois de carregar `principal.lua` e disponibilizar os dados salvos |
| `tecla(nome, caractere)` | Quando uma tecla passa de solta para pressionada |
| `atualizar(dt)` | Até 30 vezes por segundo enquanto ativo. `dt` está em segundos, limitado a `0.1`. Retorne o booleano `true` para pedir um quadro |
| `desenhar()` | Na abertura, após `tecla`, depois de `retomar` e quando `atualizar` retorna `true` |
| `pausar()` | Ao bloquear, exibir um aviso do relógio ou apagar a tela. O som do app para e seu relógio congela |
| `retomar()` | Quando o app volta ao primeiro plano. A tecla que acordou a tela ou fechou o aviso fica com o sistema |
| `encerrar()` | Ao sair normalmente com Esc ou `app.sair()`. É a última oportunidade de solicitar uma gravação |

Use `dt` para avançar animações e `desenhar()` para compor o quadro. O quadro permanece em memória entre chamadas. Use `tela.limpar()` quando quiser redesenhá-lo inteiro. O Chorinho mantém o cabeçalho separado, com o nome do app.

## Referência da API 1

### `tela` e `cor`

A área de desenho tem **240 × 114 pixels**. A origem `(0, 0)` é o canto superior esquerdo, abaixo do cabeçalho. As coordenadas e medidas aceitam números finitos de `-1024` a `1024`, com truncamento da parte fracionária. O quadro recorta o desenho nos seus limites. Largura e altura de retângulos devem ser positivas, e raios devem ser não negativos. O raio arredondado precisa ser inteiro e caber na metade do menor lado.

| Campo ou função | Uso |
|---|---|
| `tela.largura`, `tela.altura` | Largura e altura do quadro |
| `tela.limpar([cor])` | Preenche o quadro. O padrão é `cor.fundo` |
| `tela.texto(x, y, texto[, cor, tamanho, alinhamento])` | Desenha texto ou número. Tamanho inteiro de `1` a `4`, padrão `1`. Alinhamento `"esquerda"`, `"centro"` ou `"direita"`, padrão `"esquerda"` |
| `tela.larguraTexto(texto[, tamanho])` | Retorna a largura em pixels com a mesma fonte e escala de `tela.texto` |
| `tela.linha(x1, y1, x2, y2[, cor])` | Desenha uma linha |
| `tela.retangulo(x, y, largura, altura[, cor, cheio, raio])` | Desenha um retângulo, com raio opcional de canto arredondado. O raio padrão é `0` |
| `tela.circulo(x, y, raio[, cor, cheio])` | Desenha um círculo |
| `tela.triangulo(x1, y1, x2, y2, x3, y3[, cor, cheio])` | Desenha um triângulo |
| `tela.bitmap(x, y, linhas[, cor, escala])` | Desenha uma figura de uma cor. `linhas` contém até 64 strings de até 64 bytes. `#` acende um ponto e os demais caracteres deixam o fundo intacto. Escala inteira de `1` a `8`, padrão `1` |
| `cor.fundo`, `cor.texto`, `cor.secundario`, `cor.destaque`, `cor.titulo`, `cor.ativo`, `cor.perigo` | Cores do tema |
| `cor.rgb(r, g, b)` | Gera uma cor RGB565. Os componentes são inteiros de `0` a `255` |

As cores são inteiros de `0` a `65535`. O quadro usa uma paleta fixa de 16 cores, com os tons do tema. Um RGB fora da paleta é desenhado no tom disponível mais próximo. Em texto e formas, a cor padrão é `cor.texto`. `cheio` aceita um booleano e o padrão é `false`. Textos têm até 256 bytes e não podem conter bytes nulos. Passe `nil` para usar o padrão de um argumento opcional intermediário.

### Teclado, som e tempo

| Função | Uso |
|---|---|
| `teclado.pressionada(nome)` | Retorna se a tecla indicada está pressionada no ciclo atual |
| `som.tom(hz, ms)` | Solicita um tom com frequência inteira de 100 a 8.000 Hz e duração inteira de 1 a 1.000 ms |
| `som.parar()` | Para o canal de som dos apps |
| `tempo.agora()` | Retorna os milissegundos de execução do app, excluindo as pausas |
| `app.sair()` | Solicita o encerramento depois que a chamada atual terminar |
| `app.api` | Contém o número `1` |

Os nomes especiais do teclado são `cima`, `baixo`, `esquerda`, `direita`, `enter`, `espaco`, `apagar` e `tab`. No Cardputer, as setas são `;`, `.`, `,` e `/`. As demais teclas imprimíveis usam o caractere como nome. Em `tecla(nome, caractere)`, o segundo argumento traz o caractere digitado ou `""` quando a tecla não produz texto. O sistema reserva a tecla de crase para sair e G0 para bloquear. O som depende da opção global **Som dos apps** e do volume geral.

### Dados salvos

| Função | Uso |
|---|---|
| `salvos.ler()` | Retorna uma nova tabela com os últimos dados aceitos. Começa vazia se o estado estiver ausente ou inválido |
| `salvos.gravar(tabela)` | Valida e agenda uma cópia dos dados. Retorna `true` se aceitou a gravação, ou `false, motivo` se os dados forem incompatíveis |

Use textos UTF-8 sem bytes nulos, números finitos, booleanos e tabelas. Uma tabela representa um objeto de chaves de texto ou uma lista de índices `1` a `n`, sem buracos. São aceitos até quatro níveis de tabelas, incluindo a raiz, e até 4 KiB no JSON final. Ciclos, funções e outros tipos Lua não são graváveis.

O firmware grava `/apps/<id>/salvos/estado.json` em segundo plano. Uma solicitação aceita fica disponível para `salvos.ler()` antes de chegar ao cartão. Entre solicitações que ainda aguardam gravação, prevalece a última. Na saída, o Chorinho aguarda a gravação e indica falha quando ela não pôde ser concluída. Guarde um campo próprio de versão se precisar migrar o formato dos dados do app.

### Módulos e bibliotecas Lua

`require("nome")` carrega `lib/nome.lua` durante a execução inicial de `principal.lua` ou `iniciar()`. Depois disso, só devolve módulos já carregados. O nome aceita de 1 a 32 letras ASCII, dígitos, hífens ou sublinhados. Escreva o nome sem caminho e sem extensão. O resultado fica em cache durante a sessão. Se o módulo não retornar valor, `require` retorna `true`. Dependências circulares geram erro.

O firmware disponibiliza `base`, `table`, `string`, `math` e `utf8` da Lua **5.4.8**, com inteiros e números de ponto flutuante de 32 bits. `math.random` recebe uma semente do ESP32. `print(...)` escreve na serial USB quando há espaço de transmissão.

`io`, `os`, `package`, `debug`, `coroutine`, `load`, `loadfile`, `dofile`, `collectgarbage`, `warn` e `string.dump` ficam indisponíveis. A montagem de metatabelas com `__gc` é recusada. O firmware executa somente fonte Lua. O app usa a API pública para desenho, teclado, som e armazenamento e não recebe acesso direto ao microSD, aos rádios, ao USB ou ao infravermelho.

## Limites de execução

| Recurso | Limite |
|---|---|
| `principal.lua` | 32 KiB |
| Módulos Lua | Até 8 por sessão, com 16 KiB por arquivo |
| Memória da VM Lua no Cardputer | 64 KiB, além do quadro e dos buffers de leitura do firmware |
| Abertura | 2.000 ms para carregar o código e executar `iniciar()` |
| Callbacks posteriores | 250 ms por chamada |
| Dados salvos | 4 KiB e quatro níveis de tabelas |
| Quadro | 240 × 114 pixels, 4 bits por pixel, 13.680 bytes para os pixels, mais a paleta |
| Operações de biblioteca | `table.move` aceita até 4.096 elementos por chamada. `string.rep` aceita até 32.768 repetições |

O motor verifica o prazo durante instruções da Lua e ao retornar da chamada. Operações internas em C, como certas buscas de padrão, podem demorar antes de devolver o controle. Trate os limites como proteção contra erros comuns e distribua apps de origem conhecida. Faça testes na placa para confirmar uso de heap, execução com Bluetooth ligado e resposta do teclado. Um teste no computador não mede esses fatores.

## Exemplo completo com o Ventura

O [Ventura 0.2.0](../../exemplos/apps/ventura/manifesto.json) mostra como compor um app com a API 1:

1. [`principal.lua`](../../exemplos/apps/ventura/principal.lua) carrega `regras` e `dados` no início. [`lib/regras.lua`](../../exemplos/apps/ventura/lib/regras.lua) faz o sorteio e a pontuação. [`lib/dados.lua`](../../exemplos/apps/ventura/lib/dados.lua) usa linhas, círculos, triângulos e bitmaps para desenhar faces, moedas e dígitos.
2. `tecla` muda a quantidade e o tipo de dados ou inicia a rolagem. O resultado é sorteado no início. `atualizar(dt)` avança a animação até a revelação, e `desenhar()` exibe o quadro.
3. O jogo toca efeitos com `som.tom()`, lê as escolhas e os recordes em `iniciar()` e grava os dados quando mudam ou ao encerrar. O histórico fica na sessão.

## Testar e distribuir

Para rodar os testes do firmware, da API e do Ventura no Windows, prepare o [ambiente de desenvolvimento](../desenvolvimento/README.md#instalação-no-windows-x64), abra a raiz do repositório e execute:

```powershell
.\chorinho.cmd testar
```

O teste do Ventura exercita as regras e também abre o pacote com as funções Lua do firmware e periféricos simulados. Os testes do Ventura em hosts de 64 bits usam um orçamento Lua de 96 KiB para acomodar os ponteiros maiores. O orçamento do Cardputer é de 64 KiB, cuja validação para esse jogo permanece pendente na placa.

Antes de publicar uma versão, copie o pacote para o microSD e rode o [roteiro de apps na placa](../desenvolvimento/testes.md#apps-lua). Confira abertura, teclas, desenho, gravação após reiniciar e retorno de bloqueio, aviso e tela apagada. Documente os controles e a versão da API no pacote. Para manter compatibilidade com a API 1, verifique a presença de funções opcionais novas antes de chamá-las.
