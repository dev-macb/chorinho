# Plano da plataforma de apps do Chorinho

O Chorinho fornece o ambiente de execução para apps que qualquer desenvolvedor pode criar e distribuir em seu próprio projeto. O módulo **Apps** descobre e executa esses programas pelo cartão SD, sem recompilar o firmware. A API pública e versionada permite ampliar os usos do Chorinho com apps desenvolvidos e publicados de forma independente.

O **Ventura**, um jogo de dados animado, é o primeiro projeto externo previsto para integrar com o Chorinho. Seu roteiro neste plano registra as dependências da plataforma e os testes de integração. As metas do módulo Apps serão confirmadas ou ajustadas durante a validação, a partir do A0.

- [Resumo dos estágios](#resumo-dos-estágios)
- [Decisões](#decisões)
- [Organização no cartão](#organização-no-cartão)
- [Arquitetura no firmware](#arquitetura-no-firmware)
- [API 1](#api-1)
- [Limites e proteções](#limites-e-proteções)
- [Telas](#telas)
- [Estágios do módulo Apps](#estágios-do-módulo-apps)
- [Estágios do Ventura](#estágios-do-ventura)
- [Validação](#validação)
- [Riscos](#riscos)
- [Depois da API 1](#depois-da-api-1)

## Resumo dos estágios

| Estágio | Entrega | Depende de |
|---|---|---|
| [A0](#a0--viabilidade) | Viabilidade preliminar no computador. Medições na placa adiadas | — |
| [A1](#a1--regras-e-formatos) | Manifesto, configuração global e catálogo, com testes | — |
| [A2](#a2--cartão-e-instalados) | Apps do cartão listados em **Instalados** | A1 |
| [A3](#a3--execução-de-apps) | Apps em Lua abrindo, desenhando e lendo o teclado | A2 |
| [A4](#a4--som-dados-salvos-e-interrupções) | Som, dados salvos, bloqueio e avisos | A3 |
| [A5](#a5--gerenciar) | Detalhes, atualizar, ocultar e remover | A2 |
| [A6](#a6--documentação-e-fechamento) | Guia para criar apps e teste de uso na placa concluído | A4 e A5 |
| [V1](#v1--prévia-visual) | Prévia animada do Ventura aprovada | — |
| [V2](#v2--jogo-básico) | Escolher, rolar e somar | A3 e V1 |
| [V3](#v3--animação) | Dados quicando e parando um a um | V2 |
| [V4](#v4--som-festa-e-recordes) | Som, festa e recordes | A4 e V3 |
| [V5](#v5--fechamento) | Ventura validado na placa | A6 e V4 |

A prévia V1 não depende do firmware e pode ser feita em paralelo.

## Decisões

| Tema | Decisão | Motivo |
|---|---|---|
| Execução | Lua 5.4, com a versão fixa em 5.4.8 | O app é só uma pasta copiada para o cartão. O Chorinho continua no controle do bloqueio, dos alarmes e da saída |
| Binários nativos | Fora deste plano | Substituem o firmware enquanto rodam e têm acesso total ao aparelho |
| Contexto | Na tarefa do `loop()`, por eventos | Evita disputar tela, teclado e áudio com outra tarefa. O app nunca tem laço próprio |
| Formato | Campos e funções em português | Segue o `chorinho.json` e a convenção do projeto |
| Identidade | `id` igual ao nome da pasta | Impede IDs duplicados |
| Dados do app | Uma tabela salva em JSON, sem acesso livre a arquivos | Mais simples para o autor e sem caminhos para validar |
| Permissões | Fora da API 1 | Nenhuma função da API 1 acessa rádio, USB, IR ou arquivos de fora do app |
| Desenho | Quadro em memória, enviado inteiro ao painel | Evita que a animação pisque |

A Lua 5.5 já existe. A 5.4.8 foi escolhida por ser uma versão de correção de uma série madura. A troca só deve ocorrer com novos testes.

## Organização no cartão

Cada app tem uma pasta própria dentro de `/apps`, com todos os seus arquivos. Na raiz de `/apps` ficam só as configurações globais.

```text
/apps/
├── config.json              configurações globais
├── ventura/
│   ├── manifesto.json       obrigatório
│   ├── principal.lua        obrigatório, ponto de entrada
│   ├── lib/                 opcional, outros arquivos .lua
│   ├── recursos/            reservada para imagens e sons de APIs futuras
│   └── salvos/
│       └── estado.json      criado pelo Chorinho quando o app salva
└── outro-app/
    └── ...
```

O Chorinho cria `/apps` ao abrir o módulo, se ela não existir. Arquivos soltos e pastas iniciadas por ponto são ignorados no catálogo.

### Manifesto

```json
{
  "api": 1,
  "id": "ventura",
  "nome": "Ventura",
  "versao": "1.0.0",
  "descricao": "Role até seis dados e conte com a sorte."
}
```

| Campo | Regra |
|---|---|
| `api` | Inteiro, obrigatório. Neste plano, só 1 |
| `id` | Obrigatório, de 1 a 24 caracteres: `a-z`, `0-9` e hífen. Começa e termina com letra ou número. Igual ao nome da pasta |
| `nome` | Obrigatório, de 1 a 24 caracteres UTF-8 e até 48 bytes |
| `versao` | Obrigatório, três números separados por ponto, até 15 caracteres |
| `descricao` | Opcional, até 120 caracteres UTF-8 e 240 bytes |

O arquivo tem até 2 KiB. A leitura é estrita, como a do [perfil](docs/arquitetura/persistencia.md#formato-do-perfil): recusa campos desconhecidos, tipos errados, bytes nulos, caracteres de controle e conteúdo depois do JSON. A `api` é conferida primeiro, para que um app mais novo apareça como **incompatível**, e não como inválido.

### Configuração global

```json
{
  "versao": 1,
  "som": true,
  "ordem": ["ventura"],
  "ocultos": []
}
```

| Campo | Efeito |
|---|---|
| `som` | Permite ou silencia o som de todos os apps. O volume continua sendo o do aparelho |
| `ordem` | IDs que aparecem primeiro em **Instalados**. Os demais seguem em ordem alfabética |
| `ocultos` | IDs que não aparecem em **Instalados**, mas continuam em **Gerenciar** |

- O arquivo tem até 4 KiB e cada lista, até 32 IDs. IDs sem app instalado são ignorados.
- Os quatro campos são obrigatórios na versão 1. IDs repetidos em uma lista são reduzidos à primeira ocorrência.
- Um arquivo ausente ou inválido resulta nos padrões e não impede o uso dos apps. O inválido só é substituído depois de confirmação.
- Apps não leem nem gravam esse arquivo.

## Arquitetura no firmware

As camadas seguem as [regras de contribuição](docs/desenvolvimento/contribuir.md):

```text
lib/lua/                         Lua 5.4.8, licença e LEIAME com as mudanças locais
include/core/apps/
├── Manifesto.h                  campos, limites e leitura do JSON
├── ConfigApps.h                 configuração global: padrões, leitura e escrita
├── Catalogo.h                   situação de cada app, ordem e ocultos
└── CicloApp.h                   teclas, pausas e contagem do tempo do app
src/services/apps/
├── AppsSD.cpp/.h                descoberta, leitura, gravação e remoção no cartão
├── MotorLua.cpp/.h              estado Lua, limites e chamadas, sem hardware
└── ApiLua.cpp/.h                funções oferecidas aos apps
src/ui/telas/apps/
├── Instalados.cpp/.h            lista, abertura, gravação e erros dos apps
├── Gerenciar.cpp/.h             detalhes, ajustes e remoção
├── ExecucaoApp.cpp/.h           app aberto, ligado ao teclado, ao som e ao quadro
└── QuadroApp.cpp/.h             área de desenho do app
tests/native/test_apps/          regras, formatos e motor Lua
tests/native/comum/              apoio às suítes que abrem apps de exemplo
exemplos/apps/                   exemplos do guia para copiar ao cartão
```

Para respeitar as camadas, `ApiLua` não inclui nada de `ui`. Ela recebe uma tabela de funções de desenho, som e teclado, preenchida pela tela. Nos testes nativos, essa tabela aponta para funções falsas.

### Mudanças em código existente

| Arquivo | Mudança |
|---|---|
| `Submenus.cpp` | Dicas dos dois itens, hoje "Em desenvolvimento" |
| `Telas.cpp` | Linhas do registro para `Destino::Instalados` e `Destino::Gerenciar`, que já existem no menu. Entrada direta com um app aberto, como no infravermelho |
| `Som` | Canal `Apps`, já reservado no A0 |
| `Cartao` | Um `Uso` próprio para os apps, na reserva do volume |
| `platformio.ini` | `test_apps` no `test_ignore` do `cardputer`. `MotorLua.cpp` no `build_src_filter` do `native` |

O bloqueio e os avisos chegam ao app pela função `interromper` do [contrato das telas](src/app/Telas.h), e o retorno, por `retomar`.

### Posse do cartão

`Cartao` tem um único volume, reservado por um `Uso` de cada vez. O módulo segue a regra de [posse do cartão](docs/arquitetura/concorrencia.md#posse-do-cartão):

1. Monta ao entrar em **Instalados** ou **Gerenciar** e fecha ao voltar ao submenu.
2. Descobre, lê, grava e remove em segundo plano, com `Cartao::TarefaSD`.
3. Só uma operação por vez. A interface lê o resultado depois da publicação.
4. Confere a presença do cartão a cada 2 s, como o explorador, mas nunca durante uma operação.

A exceção é `require`, que lê arquivos pequenos de `lib/` no próprio `loop()`, somente durante a abertura do app.

### Gravação segura

`config.json` e `estado.json` usam a mesma rotina: gravar em `.tmp`, reler e comparar, renomear o atual para `.bak`, renomear o `.tmp` e apagar o `.bak`. Na leitura, se o `.json` faltar e o `.bak` existir, vale o `.bak`. Um `.tmp` que sobrou é descartado na gravação seguinte.

[PerfilSD.cpp](src/services/armazenamento/PerfilSD.cpp) já faz essa troca, mas exige recuperação manual. A parte comum pode ser extraída sem mudar o comportamento do perfil.

### Ciclo de vida

```mermaid
stateDiagram-v2
    [*] --> Lendo: Enter no app
    Lendo --> Carregando: código lido do cartão
    Lendo --> Erro: falha no cartão
    Carregando --> Ativo: iniciar()
    Carregando --> Erro: erro no código
    Ativo --> Pausado: bloqueio, aviso ou tela apagada
    Pausado --> Ativo: retorno
    Ativo --> Encerrando: Esc ou app.sair()
    Ativo --> Erro: erro, tempo ou memória
    Encerrando --> [*]: salva e libera tudo
    Erro --> [*]: Enter ou Esc
```

Ao encerrar por qualquer motivo, o Chorinho para o som do app, fecha o estado Lua, libera o quadro e volta à lista com o app selecionado. No encerramento normal, espera também a gravação pendente.

## API 1

O [guia de desenvolvimento de apps](docs/apps/README.md) reúne a referência da API implementada, seus limites e o exemplo Ventura.

### Funções que o app define

Todas são opcionais, exceto `desenhar`.

| Função | Quando é chamada |
|---|---|
| `iniciar()` | Uma vez, depois de carregar o código |
| `tecla(nome, caractere)` | A cada tecla pressionada |
| `atualizar(dt)` | Até 30 vezes por segundo. `dt` é o tempo em segundos, limitado a 0,1. Retorna `true` para pedir o desenho |
| `desenhar()` | Depois de `iniciar`, de `tecla`, do retorno de uma pausa ou quando `atualizar` retorna `true` |
| `pausar()` | Ao entrar em pausa |
| `retomar()` | Ao voltar da pausa |
| `encerrar()` | Antes de fechar. É a última chance de salvar |

### Funções que o Chorinho oferece

A área do app tem **240 × 114 pixels**, com a origem abaixo do cabeçalho. O cabeçalho mostra o nome do app e é desenhado pelo Chorinho.

| Função | Efeito |
|---|---|
| `tela.largura`, `tela.altura` | 240 e 114 |
| `tela.limpar(cor)` | Preenche a área. Sem cor, usa o fundo do tema |
| `tela.texto(x, y, texto, cor, tamanho, alinhamento)` | Tamanho de 1 a 4. Alinhamento `"esquerda"`, `"centro"` ou `"direita"` |
| `tela.larguraTexto(texto, tamanho)` | Largura em pixels |
| `tela.linha(x1, y1, x2, y2, cor)` | Linha |
| `tela.retangulo(x, y, l, a, cor, cheio, raio)` | Retângulo, com cantos arredondados opcionais |
| `tela.circulo(x, y, r, cor, cheio)` | Círculo |
| `tela.triangulo(x1, y1, x2, y2, x3, y3, cor, cheio)` | Triângulo |
| `tela.bitmap(x, y, linhas, cor, escala)` | Figura de uma cor. `linhas` é uma lista de textos com `#` nos pontos acesos |
| `cor.fundo`, `cor.texto`, `cor.secundario`, `cor.destaque`, `cor.titulo`, `cor.ativo`, `cor.perigo` | Cores do tema |
| `cor.rgb(r, g, b)` | Outra cor, aproximada para as disponíveis no quadro |
| `teclado.pressionada(nome)` | Estado atual da tecla |
| `som.tom(hz, ms)` | Tom curto, de 100 a 8.000 Hz e até 1.000 ms |
| `som.parar()` | Interrompe o som do app |
| `salvos.ler()` | Tabela salva. Vazia na primeira vez |
| `salvos.gravar(tabela)` | Agenda a gravação. Retorna `true`, ou `false` e o motivo |
| `tempo.agora()` | Milissegundos desde a abertura, sem contar as pausas |
| `app.sair()` | Encerra depois da chamada atual |
| `app.api` | Versão da API |

**Teclas:** `cima`, `baixo`, `esquerda`, `direita`, `enter`, `espaco`, `apagar`, `tab` ou o próprio caractere. As setas são `;`, `.`, `,` e `/`, como no restante do Chorinho. Quem precisa do texto digitado usa o segundo parâmetro. **Esc** e **G0** não chegam ao app: o primeiro sempre encerra e o segundo sempre bloqueia.

**Dados salvos:** textos UTF-8 sem bytes nulos, números finitos, booleanos e tabelas, com até quatro níveis e 4 KiB em JSON. Uma tabela usa chaves de texto ou índices consecutivos a partir de 1. O arquivo é lido antes de `iniciar`. `salvos.ler()` devolve uma cópia do estado mais recente aceito, mesmo quando a gravação ainda está na fila. Se houver várias gravações seguidas, vale a última. Falhas de gravação são informadas no encerramento.

**Bibliotecas da Lua:** `base`, `table`, `string`, `math` e `utf8`, sem as funções removidas em [limites e proteções](#limites-e-proteções). `require("nome")` carrega `lib/nome.lua` durante a abertura e guarda o resultado durante a sessão. Os nomes dos módulos aceitam até 32 letras ASCII, dígitos, hífens ou sublinhados. `math.random` começa com uma semente do gerador do ESP32. `print` escreve na serial.

### Exemplo mínimo

```lua
local valor = 1

function tecla(nome)
  if nome == "enter" then
    valor = math.random(6)
    som.tom(880, 60)
  end
end

function desenhar()
  tela.limpar()
  tela.texto(120, 35, valor, cor.destaque, 4, "centro")
  tela.texto(120, 98, "Enter: sortear   Esc: sair", cor.secundario, 1, "centro")
end
```

### Compatibilidade

- Funções novas e compatíveis podem entrar na API 1. O app confere se existem, por exemplo com `if som.novaFuncao then`.
- Remover ou mudar o sentido de uma função exige a API 2.
- O firmware declara as versões que aceita e recusa as outras com uma mensagem clara.

## Limites e proteções

| Recurso | Limite inicial (*meta*) | Ao ultrapassar |
|---|---|---|
| Apps no catálogo | 32 | Avisa que há apps além do limite |
| `principal.lua` | 32 KiB | Recusa a abertura |
| Cada arquivo de `lib/` | 16 KiB, até 8 arquivos | Erro na abertura |
| Memória da Lua | 64 KiB | Erro e encerramento |
| Abertura do app | 2 s de execução | Erro e encerramento |
| Cada chamada depois de aberto | 250 ms | Erro e encerramento |
| Quadro | 13.680 bytes em 4 bits por ponto, mais a paleta | Não abre se faltar memória |

O quadro de 16 cores conserva os tons do tema e aproxima as demais cores ao tom mais próximo da paleta. O A3 reserva 16 KiB para a pilha do `loop()` enquanto a medição na placa estiver pendente.

O **limite de memória** fica no alocador entregue a `lua_newstate`. O **limite de tempo** usa `lua_sethook` por contagem de instruções. Depois do primeiro estouro, a interrupção se repete, para que um `pcall` do app não a esconda.

Regras do motor:

- Toda entrada na Lua passa por `lua_pcall`, inclusive a criação das funções da API.
- Somente código em texto (`"t"`). Bytecode é recusado, porque pode corromper a memória do motor.
- Ficam de fora `io`, `os`, `debug`, `package`, `coroutine`, `load`, `loadfile`, `dofile`, `collectgarbage` e `string.dump`. O `require` é próprio e só aceita nomes simples.
- `setmetatable` recusa `__gc`: a interrupção por tempo não age dentro de finalizadores.
- As funções da API validam tipo e faixa. Coordenadas fora da tela são cortadas.
- Nas funções da API, um erro da Lua salta por cima dos destrutores do C++. Não pode haver `std::string` ou outro objeto com destrutor ativo no momento do erro.
- `LUA_32BITS` usa inteiros e decimais de 32 bits, mais leves no ESP32-S3. A opção é definida em `luaconf.h` e precisa constar no LEIAME da biblioteca.

Isso protege contra erros comuns, **não contra um app malicioso**. Uma função interna da Lua, como uma busca de padrão muito custosa, não é interrompida pelo limite de tempo. O A3 restringe `table.move` a 4.096 elementos e `string.rep` a 32.768 repetições. Por isso, instale somente apps de confiança. Nenhum app abre sozinho no boot: reiniciar sempre recupera o aparelho.

### Interrupções

| Evento | Efeito no app |
|---|---|
| Bloqueio (G0) | Chama `pausar`, para o som e congela o tempo |
| Aviso do relógio | Igual ao bloqueio |
| Tela apagada | Igual ao bloqueio. A primeira tecla só reacende a tela |
| Retorno | Chama `retomar` e `desenhar`. O próximo `dt` não inclui a pausa |
| Cartão removido | Encerra com aviso. A última gravação pode ter se perdido |
| Bateria baixa | Sem mudança |

Se a memória do quadro fizer falta ao bloqueio, ele é liberado na pausa e recriado no retorno.

## Telas

**Instalados.** Lista os apps válidos e visíveis, na ordem configurada. Enter abre e Esc volta.

| Situação | Mensagem |
|---|---|
| Sem cartão | "Cartão indisponível", com nova tentativa |
| Nenhum app | "Nenhum app em /apps" |
| Erro no app | Nome, arquivo, linha e mensagem, com quebra de texto |

**Gerenciar.** Tem **Voltar**, **Atualizar lista**, **Som dos apps** e **Projetos**, com a quantidade de apps. O submenu **Projetos** lista todos os apps, com a situação à direita: válido, oculto, incompatível ou inválido. Enter abre os detalhes:

- nome, versão, descrição e, se houver, o motivo da recusa;
- **Mostrar** ou **Ocultar**;
- **Apagar dados**, com a confirmação "Apaga só os dados salvos";
- **Remover**, com a confirmação "Apaga o app e os dados salvos".

A remoção só age em uma pasta direta de `/apps` com nome válido, até quatro níveis de profundidade. Ela apaga o `manifesto.json` por último, para que uma remoção interrompida ainda possa ser identificada e repetida. Pastas com nome fora da regra são listadas, mas a remoção delas fica com o explorador ou o computador.

## Estágios do módulo Apps

Cada estágio é uma branch a partir de `dev` e um PR pequeno, que compila sozinho. Um estágio só é marcado depois da validação indicada nele.

### A0 — Viabilidade

**Decisão:** seguir para a implementação com os builds e testes nativos aprovados. As medições do A0 na placa ficam pendentes.

Responde se a Lua cabe no aparelho com folga. Roteiro e resultados em [viabilidade-lua.md](docs/projeto/viabilidade-lua.md). O código da medição é descartável e fica fora da `dev`.

- [ ] Anotar a referência sem Lua: tamanho do firmware, heap livre, heap mínimo e maior bloco livre no menu, com Bluetooth desligado e ligado.
- [x] Incluir a Lua 5.4.8 em `lib/lua`, conferindo o SHA-256 publicado, e ativar `LUA_32BITS`.
- [ ] Rodar um script fixo com seis dados animados, som e quadro de 240 × 114.
- [ ] Medir memória da Lua, quadros por segundo, tempo de cada etapa e pilha restante do `loop()`.
- [ ] Forçar laço infinito, falta de memória e recursão profunda.
- [ ] Repetir 50 aberturas e encerramentos e comparar o heap.

| Medida | Critério para seguir (*meta*) |
|---|---|
| Firmware | Até 80% da partição, ou 2.611 KiB de 3.264 KiB |
| Heap livre com o app aberto e Bluetooth ligado | Pelo menos 60 KiB |
| Animação de seis dados | Pelo menos 25 quadros por segundo |
| Pilha do `loop()` | Pelo menos 2 KiB livres no pior caso |
| Erros forçados | Todos voltam ao menu, sem reiniciar |
| 50 ciclos | Sem queda contínua do heap |

Se a pilha não bastar, as opções são `SET_LOOP_TASK_STACK_SIZE` ou um limite menor de recursão na Lua. Se faltar memória, tentar um quadro de 4 bits com paleta (13.680 bytes), depois um limite menor para a Lua, depois exigir Bluetooth desligado. **Se ainda assim não couber, o plano para aqui e o caminho é revisto.**

**Entrega:** tabela de medidas na placa e revisão dos limites após o ensaio. A documentação do A6 registra o contrato dos apps Lua vigente no firmware.

### A1 — Regras e formatos

- [x] `Manifesto.h`, `ConfigApps.h` e `Catalogo.h`, sem hardware.
- [x] Situações do catálogo: válido, incompatível, manifesto ausente, grande ou inválido, ID diferente da pasta e código ausente.
- [x] Suíte `test_apps`, incluída no `test_ignore` do `cardputer`.

**Testes:** cada campo ausente, com tipo errado, no limite e acima dele; UTF-8 inválido; campo desconhecido; conteúdo após o JSON; IDs com maiúsculas, `..`, barras e hífen nas pontas; `api` 0 e 2; ordem com IDs repetidos ou inexistentes; configuração ausente e inválida.

**Pronto quando:** testes e compilação passam. Nada muda no uso do aparelho.

### A2 — Cartão e Instalados

- [x] `AppsSD`: montar, criar `/apps`, descobrir apps e ler a configuração em segundo plano.
- [x] Tela **Instalados** com carregamento, lista, vazio, erro e retirada do cartão.
- [x] Registro da tela em `Telas.cpp`.
- [x] Nomes das telas nas métricas de desempenho.

**Instalados** mostra o nome e a versão dos apps válidos e visíveis. O ambiente experimental `cardputer_lua` mantém o acesso ao ensaio de viabilidade pelo mesmo menu.

**Validação na placa:** sem cartão, cartão vazio, 1, 5 e 33 apps, app inválido entre válidos, retirada durante a leitura e com a lista aberta, bloqueio durante a leitura. Conferir também pastas criadas no Windows, pois o ID precisa chegar em minúsculas.

**Pronto quando:** a lista funciona, e o explorador, o reprodutor e o gravador continuam abrindo o cartão depois dela.

### A3 — Execução de apps

- [x] `MotorLua` com alocador limitado, interrupção por tempo, bibliotecas reduzidas e `require`.
- [x] `QuadroApp` e as funções `tela`, `cor`, `teclado`, `tempo` e `app`.
- [x] Ciclo de vida, tela de erro e liberação completa.
- [x] Esc sempre encerrando, com a tecla sincronizada ao voltar para a lista.
- [x] App [`exemplos/apps/ola`](exemplos/apps/ola), um contador simples que guarda o valor ao sair.

**Testes nativos:** erro de sintaxe e de execução, laço infinito, laço infinito dentro de `pcall`, falta de memória, recursão profunda, bytecode, cada função removida, `__gc`, `require` com `../`, argumentos inválidos na API e estado limpo entre dois apps.

**Validação na placa:** abrir, usar e sair 50 vezes sem perda de heap e com os erros forçados do A0.

**Pronto quando:** um app alterado no cartão roda com a mudança, sem recompilar.

### A4 — Som, dados salvos e interrupções

- [x] `som`, em um canal livre do alto-falante, respeitando o volume e a opção global. Canal registrado em [recursos compartilhados](docs/arquitetura/concorrencia.md#recursos-compartilhados).
- [x] Rotina de gravação segura e `salvos`.
- [x] Espera da gravação pendente ao encerrar, com aviso de falha.
- [x] Pausa e retorno no bloqueio, no aviso e com a tela apagada.

**Testes nativos:** ida e volta dos dados, tabelas com ciclo, níveis demais, acima de 4 KiB, função dentro da tabela e recuperação pelo `.bak`.

**Validação na placa:** cada linha da tabela de [interrupções](#interrupções) e retirada do cartão durante a gravação.

**Pronto quando:** os dados sobrevivem ao reinício e o app continua de onde parou depois de cada interrupção.

### A5 — Gerenciar

- [x] Submenu **Projetos** com a lista completa, a situação e o motivo da recusa.
- [x] Detalhes, mostrar ou ocultar, som dos apps e atualizar lista.
- [x] Exclusão só dos dados salvos, com confirmação.
- [x] Remoção em segundo plano, com confirmação e foco no item vizinho.

**Validação na placa:** remover app válido, inválido, com subpastas e com arquivo somente leitura; retirar o cartão no meio e repetir; conferir que nada fora da pasta do app mudou.

**Pronto quando:** dá para instalar, ocultar, atualizar e remover um app sem usar o explorador.

### A6 — Documentação e fechamento

- [x] [Manual de apps](docs/manual/apps.md) para instalar, usar, gerenciar e resolver erros.
- [x] [Módulo Apps](docs/modulos/apps.md) com o funcionamento interno, os dados de build e as medições pendentes.
- [x] [Guia da API 1](docs/apps/README.md) para criar, testar, distribuir e instalar apps em projetos independentes, com referência e limites.
- [x] Atualizar mapa dos menus, arquitetura, concorrência, persistência, plataforma, testes, requisitos RF22 a RF25 e README.
- [x] Gravar o firmware padrão, instalar os apps pelo microSD e confirmar o funcionamento na placa. O [registro da bancada](docs/desenvolvimento/testes.md#registro-da-bancada) identifica o pacote testado e os cenários que ficaram sem registro individual.

**A6 fechado.** O exemplo do guia foi executado no computador com a API do firmware. Na placa, a instalação pelo microSD e o uso dos apps foram confirmados pelo operador.

## Estágios do Ventura

O **Ventura** é um sorteador de dados animado, com código, arte, testes e versões no repositório do próprio jogo. A integração usa a API pública do Chorinho. Se o Ventura precisar de uma função adicional, ela pode ser proposta como uma capacidade geral da API, disponível a outros apps.

O projeto Ventura publica o pacote de instalação. Para jogar, copie a pasta `ventura` do pacote para `/apps/ventura` no cartão SD.

**Situação do código:** a versão 0.2.0 de `exemplos/apps/ventura` é uma cópia instalável de referência para a integração. Os testes em `tests/native/test_ventura` verificam as regras e exercitam a API Lua do firmware com periféricos simulados. A versão 0.1.0 foi testada no Cardputer. A 0.2.0 ainda não.

O jogo mantém cerca de 51 KiB em uso, de um limite de 64 KiB, medidos no computador em 32 bits. É bem mais que os 17 KiB do script do A0. O critério de memória do A0 deve considerar essa diferença.

### Regras

| Item | Definição |
|---|---|
| Quantidade | De 1 a 6 dados ou moedas |
| Tipos | Moeda, D4, D6, D8, D10, D12 e D20. Todos os dados da rolagem são do mesmo tipo |
| Sorteio | Um `math.random(lados)` por dado, feito no início. A animação só revela o resultado |
| Total | Soma, exibida depois que o último dado para |
| Todos iguais | A partir de dois dados. Brilho com dois, festa com três ou mais |
| Soma máxima | "Máximo!", com festa a partir de dois dados |
| Recorde | Maior soma de cada combinação de tipo e quantidade. Moedas não têm recorde |
| Moeda | Dado de dois lados: cara ou coroa. Uma moeda mostra o nome do lado, e duas ou mais, o número de caras |
| Todas as moedas iguais | "Só caras!" ou "Só coroas!" a partir de três, com festa e suspense a partir de quatro |

### Controles

| Tecla | Ação |
|---|---|
| Esquerda e direita | Mudar a quantidade |
| Cima e baixo | Mudar o tipo |
| Enter ou espaço | Rolar. Durante a animação, mostra o resultado na hora |
| `H` | Últimas dez rolagens desde a abertura |
| Esc | Sair |

### Estados

```mermaid
stateDiagram-v2
    [*] --> Pronto
    Pronto --> Rolando: Enter
    Rolando --> Revelando: 0,7 s
    Revelando --> Resultado: último dado parou
    Rolando --> Resultado: Enter
    Revelando --> Resultado: Enter
    Resultado --> Festa: iguais ou máximo
    Festa --> Resultado: 1,8 s
    Festa --> Rolando: Enter
    Resultado --> Rolando: Enter
    Resultado --> Pronto: mudar quantidade ou tipo
    Pronto --> Historico: H
    Resultado --> Historico: H
    Historico --> Pronto: H
```

### V1 — Prévia visual

- [x] Prévia do jogo na escala de 240 × 135 e com as cores do tema do Chorinho.
- [x] Todas as quantidades, D6 com pontos e os outros tipos com silhueta própria e número.
- [x] Rolagem, revelação, brilho e festa, com controle de velocidade.

**Visual aprovado em 26/12/2026.** A referência visual pertence ao projeto Ventura. A integração usa as seguintes especificações:

| Item | Valor aprovado |
|---|---|
| Até três dados | Uma fileira, lado de 44 pixels, total abaixo |
| De quatro a seis | Duas fileiras, lado de 36 pixels, total à direita |
| Cores | D4 verde, D6 branco, D8 azul, D10 roxo, D12 laranja e D20 vermelho, com a lateral mais escura |
| Paradas | A primeira em 0,95 s e as demais a cada 0,25 s. Seis dados levam 2,2 s |
| Suspense | Mais 0,7 s no último dado, com contorno piscando |
| Quando há suspense | Os anteriores são todos iguais, com três dados ou mais, ou todos máximos, com dois ou mais |
| Festa | 24 confetes, dados pulando e contorno piscando por 1,8 s. Sem personagem |
| Rótulo da combinação | `3D6` ou `3 moedas` |

A moeda entrou depois, na versão 0.2.0. Ela é amarela com borda laranja, gira no eixo horizontal e mostra um rosto na cara e uma coroa na coroa. O visual foi aprovado em 26/12/2026.

O jogo usa 15 cores, portanto cabe em um quadro de 16 cores com paleta.

### V2 — Jogo básico

- [x] `principal.lua` com estados e controles.
- [x] `lib/regras.lua` com sorteio, soma, iguais e máximo, sem desenho.
- [x] `lib/dados.lua` com o desenho de cada tipo.
- [x] Teste nativo de `regras.lua` pelo `MotorLua`: valores sempre entre 1 e o número de lados, somas e eventos especiais.

**Pronto quando:** todas as 42 combinações rolam e cabem na tela, sem animação.

### V3 — Animação

- [x] Entrada pela lateral, quique com perda de energia e troca de faces cada vez mais lenta.
- [x] Parada um a um, com um pequeno tranco, nos tempos aprovados no V1.
- [x] Suspense no último dado, nas condições aprovadas no V1.
- [x] Movimento calculado por `dt`, sem depender dos quadros por segundo.
- [x] Tabelas reaproveitadas entre quadros, para evitar pausas da coleta de memória.

**Pronto quando:** seis dados mantêm pelo menos 25 quadros por segundo na placa. O código está pronto e falta essa medição.

### V4 — Som, festa e recordes

- [x] Tique nas trocas de face, batida grave em cada parada e um arpejo curto na festa.
- [x] Festa com até 24 confetes, sem referência ao Chorinho.
- [x] Última escolha e recordes em `salvos`, gravados só quando mudam.
- [x] Aviso discreto de novo recorde, a partir da segunda rolagem da combinação.

**Pronto quando:** o jogo fica completo também sem som, e os recordes sobrevivem ao reinício. O código está pronto e falta conferir na placa.

### V5 — Fechamento

- [ ] Bloqueio, aviso e tela apagada no meio da rolagem.
- [ ] 200 rolagens seguidas sem erro nem crescimento contínuo de memória. Passou no computador, falta na placa.
- [x] `salvos/estado.json` corrompido ou de outra versão: o jogo volta aos padrões e continua.
- [ ] Instruções de instalação e uso publicadas pelo projeto Ventura.

**Pronto quando:** o jogo passa no roteiro da placa e a versão 1.0.0 é publicada pelo projeto Ventura como um pacote instalável no Chorinho.

## Validação

Em todos os estágios com código:

```powershell
.\chorinho.cmd testar
```

```powershell
.\chorinho.cmd compilar
```

```powershell
.\.venv\Scripts\python.exe tools\verificar_camadas.py
```

O GitHub Actions repete essas verificações em cada PR. Compilar não comprova o funcionamento no aparelho. Antes de gravar, siga o [backup da flash](docs/desenvolvimento/recuperacao.md).

Roteiro final na placa:

| Teste | Resultado esperado |
|---|---|
| Instalar por **USB → Transferências** | O app aparece ao abrir **Instalados** |
| Alterar o código no computador | A mudança vale na próxima abertura |
| App com erro, laço infinito ou memória demais | Mensagem clara e retorno à lista |
| Remover o cartão em cada tela | Aviso, sem travar |
| Bloqueio, alarme e tela apagada | Pausa e retorno corretos |
| Alternar apps, áudio, explorador e gravador | Cartão e som funcionam em todos |
| Bluetooth ligado | Os apps abrem ou avisam que falta memória |
| Remover um app | Só a pasta dele é apagada |

## Riscos

| Risco | Como tratar |
|---|---|
| Falta de RAM, pois o projeto não usa PSRAM | A0 antes de tudo, limites fixos e quadro de 4 bits como alternativa |
| Memória fragmentada impede alocar o quadro | Reservar o quadro antes de criar a Lua e medir o maior bloco livre |
| Pilha insuficiente no `loop()` | Medir no A0 e ajustar pilha ou recursão |
| Chamada longa atrasa alarme e bloqueio | Limite de 250 ms por chamada |
| Falha grave dentro da Lua reinicia o aparelho | Nenhum app abre no boot. Testes do motor no computador |
| Autores passam a depender de detalhes não documentados | API versionada e só com o que está no guia |
| O escopo cresce antes da base ficar pronta | Itens novos vão para a lista abaixo |

## Depois da API 1

Sem compromisso de ordem:

- Imagens e sons de `recursos/`.
- **Permissões** para infravermelho, teclado HID, Wi-Fi e GPIO. O app declara no manifesto, o usuário aceita no aparelho e a decisão fica na NVS, vinculada ao ID. Uma permissão nova pede outra confirmação.
- Entrada de texto pronta e menus com o visual do Chorinho.
- Binários nativos na partição `app1`.
