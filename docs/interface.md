# Interface do Cardputer

A tela tem 240 × 135 pixels. O cabeçalho ocupa as linhas 0 a 19, o separador fica na linha 20 e o conteúdo começa na 21. As medidas compartilhadas ficam em `src/ui/Layout.h` e as cores em `src/ui/Tema.h`. A margem de 8 pixels deixa 224 pixels úteis. Use `centralizar` para ocupar essa área e `escrever` para texto com centro e largura próprios. Para medir um texto antes de desenhar, selecione a fonte com `fonte` e a escala de `Layout::Fonte` correspondente.

As listas exibem quatro linhas de 22 pixels com passo de 24 pixels. O texto começa em `Layout::Lista::texto`, inclusive durante a rolagem. A grade do diagnóstico usa `Layout::Grade`. As posições específicas de uma tela ficam junto ao código que a desenha.

## Camadas

`app` → `ui` → `services` → `config` → `core`. Cada camada pode usar as que estão abaixo, nunca as de cima. `app` guarda o ciclo principal e os eventos globais. Para alterar o perfil, use `Config::alterar`, que muda só os campos informados, valida e grava. Depois de mover ou criar arquivos, execute:

```powershell
python scripts/verificar_camadas.py
```

## Como acrescentar uma tela

1. Coloque as regras que podem ser testadas no computador na pasta do assunto em `include/core`. Mantenha o acesso ao hardware em `src/services`.
2. Em uma pasta própria de `src/ui/telas`, receba os dados necessários para desenhar a tela. O carrossel recebe `const Estado&` e deixa a navegação com o controlador em `Aplicacao.cpp`.
3. Use as cores de `Tema.h`, `cabecalho`, `escrever` e `dica` de `Texto.h`. Para opções, use `linhaLista` e `rolagemLista`. Cadastre o símbolo em `Icones.h` na ordem do enum.
4. Ao trocar de tela, deixe `desenharConteudo` parar a rolagem e limpar a área abaixo do separador. Para um título comum, `cabecalho` já limpa o topo. Ao restaurar a barra de status, use `EventosGlobais::restaurarStatus()` para recompor todos os campos.

## Navegação e configurações

Em `Aplicacao.cpp`, encaminhe a entrada à ferramenta aberta antes de consultar a seleção do submenu. O explorador tem prioridade sobre as configurações enquanto a tela de formatação está aberta. Ao sair, o menu de armazenamento mantém a seleção. `Configuracoes.cpp` guarda os valores em edição e acompanha o resultado da importação e da exportação.

Em `NavegacaoExplorador.h`, use `navegarLista` para a lista de arquivos, `navegarPrevia` para o visualizador e `navegarTela` para as telas de informação e reprodução. Essas funções recebem o estado e devolvem um comando sem acessar o cartão ou a tela. Para acrescentar um destino, teste primeiro a decisão em `test/test_navegacao/test_explorador.h` e implemente o efeito em `Explorador.cpp`.

O retorno na raiz do cartão mostra o resumo. Na raiz de áudio e na lista de scripts, fecha o explorador. Dentro de uma subpasta, restaura a seleção da pasta anterior. A navegação entre páginas usa a tarefa de leitura. Enquanto ela estiver ativa, trate apenas o cancelamento permitido para a operação. Exclusão e formatação passam por `Cartao::Confirmacao`.

## Tarefas do cartão e desenho

O explorador, o diagnóstico e a transferência de perfis usam `Cartao::executarEmSegundoPlano`. A função que executa o trabalho deve retornar normalmente. O serviço encerra a tarefa do FreeRTOS. Cada fluxo mantém seu próprio resultado.

No explorador, `iniciarLeitura` recebe a operação e a tela de destino. `TarefaSD` aceita uma operação por vez. A tarefa publica o resultado somente depois de terminar o acesso aos dados. Enquanto isso, `IndicadorSD` desenha o andamento sem percorrer a lista do cartão. Quando a tarefa termina, `Vista` recebe referências constantes para desenhar a tela de destino.

- Leituras comuns só exibem o indicador depois de 120 ms. A montagem respeita o tempo mínimo configurado.
- Esc em uma leitura solicita a saída. O controlador espera a publicação antes de liberar os recursos.
- A transferência arbitra o cancelamento pelo progresso atômico. Salvar nomes, excluir e formatar ignoram pedidos de cancelamento durante a escrita.

## Infravermelho

O submenu abre quatro opções. Use `linhaLista` no menu e no formulário e `botaoGrade` nos controles. `moverGrade` percorre duas colunas e trata a última célula larga do ar-condicionado. Ao mover o foco, repinte as duas células afetadas. Ao trocar de protocolo, repinte o protocolo e o endereço, cuja faixa muda. A confirmação reaproveita os botões de `Confirmacao.h` e começa em Cancelar.

Em `include/core/conectividade/Infravermelho.h`, `Formulario::aplicar` produz o pedido de envio após a confirmação explícita. `Codigo` contém a variante NEC, o endereço de 8 ou 16 bits e o comando de 8 bits. O codificador gera um único quadro com o comando e seu complemento. Para NEC clássico, gera também o complemento do endereço. As três grades aguardam perfis locais por modelo e mantêm cinza os botões sem comando mapeado.

Em `src/services/conectividade/Infravermelho.h`, `iniciar()` configura o canal 3 do RMT e deixa o boot seguir em caso de falha. O LED RGB usa o canal 0 via Arduino. `emissor()` informa disponibilidade, estado e motivo de falha. `transmitir(codigo)` deve ser chamado no loop após a confirmação. Seu retorno indica se a emissão iniciou. `atualizar()` consulta o periférico e para o canal se houver erro ou se o prazo de 150 ms expirar. `cancelar()` para o canal se o quadro ainda estiver em transmissão. A UI apresenta **Enviado** após a conclusão do RMT. A disponibilidade indica que o periférico foi configurado. O driver não mede a luz do LED nem recebe resposta do aparelho.

O quadro NEC cabe em um bloco do RMT no ESP32-S3. O serviço carrega o quadro inteiro no periférico e lê os bits de conclusão e erro do canal sem depender de uma tarefa bloqueada. Esc, o disfarce e os avisos do relógio podem cancelar um envio em curso. [Driver RMT do ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/v4.4.8/esp32s3/api-reference/peripherals/rmt.html)

## Eventos globais

`EventosGlobais::atualizar` roda antes da navegação. O resultado `Menu` libera o processamento normal. `Consumido` encerra o ciclo. `Restaurar` recompõe a tela e sincroniza a tecla anterior. Um aviso sobre o bloqueio preserva a posição da animação e impede que G0 libere o menu durante o aviso.

## Cenas do bloqueio

`EventosGlobais` reúne os sinais do aparelho em `Bloqueio::Sinais`. O estado do SD é lido a cada quadro e os demais a cada cinco segundos ou quando a carga muda. `Pilha` decide a próxima cena e `Motor` avança em passos fixos de 40 ms. `Cena` só desenha, sem alterar o motor.

Para acrescentar uma notificação, inclua o item em `Item`, o sinal em `Motor::notificar`, uma função de cena com entrada, ciclo e saída e o objeto em `Cena`. Se ela tiver ícone, mantenha-a antes de `Baixa` e atualize `desenharIcones` em `BarraStatus.cpp`. Quatro ícones ocupam todo o espaço à esquerda da hora.

Chame `comecarCiclo` quando a pose estiver pronta: é nesse momento que a vez do item é contada. Restaure na saída todas as poses alteradas, porque a cena seguinte parte delas.

## Atualização parcial

Para mover a seleção dentro de uma lista, calcule `Linhas::mudanca(antes, atual)`. Se a janela mudou, solicite o desenho completo. Caso contrário, use `atualizarLinhas` e filtre os itens com `linhas.inclui(i - inicio)`. A função interrompe a rolagem anterior, limpa as linhas afetadas e o rodapé e chama o desenho dentro de uma transação. O cabeçalho e o indicador de posição permanecem na tela. Na lista paginada do SD, use os índices locais somente dentro da mesma página.

Os manipuladores de ação retornam `true` para solicitar que o menu recomponha o conteúdo. Depois de uma atualização parcial, retornam `false` para evitar outra limpeza. Ao trocar de tela ou retornar do bloqueio, mantenha o desenho integral.

| Tela | Região atualizada |
|---|---|
| Listas e ajustes | Linha anterior, linha selecionada e rodapé |
| Confirmação | Faixa dos dois botões |
| Data e hora | Hora ou data, ambas na troca de grupo, e mensagem quando muda |
| Áudio em reprodução | Contador e barra de progresso |
| Editor de nomes | Campo e mensagem de validação |
| Prévia em movimento | Linha antiga e nova dentro da página |
| Diagnóstico | Blocos alterados, teclas pressionadas ou soltas e contador |

## Atualizações periódicas

Guarde os valores exibidos e redesenhe só as regiões alteradas. Compare a representação visível sempre que possível. Por exemplo, a barra de bateria tem 16 pixels e vários níveis correspondem à mesma largura. Uma leitura inválida precisa de um contorno próprio.

Para texto deslizante, use `Rolagem::Rotulo`. Meça a largura com a fonte ativa ao preparar o rótulo e repita a preparação quando o conteúdo, a fonte ou a área mudar. O método `mudou` indica quando desenhar. O primeiro quadro é obrigatório mesmo que o texto caiba. Teste nomes longos e curtos nas opções de colar e excluir.

No gravador, `painel(true)` recompõe o espectro e o tempo após a limpeza. Nas atualizações seguintes, `painel()` pinta a diferença de altura e a marca de cada barra alterada. O contador só muda a cada segundo de áudio gravado. O estado adicional é um vetor de 28 alturas e um contador.

## Medição

Para acompanhar os custos de cada tela, use a [variante com métricas](desempenho.md). Em um novo desenho integral, identifique a tela com `UI_TELA` dentro do escopo de `UI_COMPLETA()`. Para uma região atualizada de forma independente, use `UI_PARCIAL()` depois das condições que descartam atualizações sem mudança. A medição externa já inclui as funções chamadas dentro dela.

## Validação

Execute `chorinho.cmd testar` e `chorinho.cmd compilar`. Os testes de desenho reconstroem os mapas de bits e comparam todas as transições entre alturas de 0 a 46 com um desenho completo.

No aparelho, confira o retorno do submenu e do disfarce, a virada do minuto e a indicação de carga. Teste nomes longos e curtos nas opções de colar e excluir.

No gravador, alterne entre silêncio e som, pause e retome. Confira se as barras desaparecem sem rastros e se o tempo permanece parado durante a pausa.

Na validação física, mova o foco de um nome longo para outro curto, atravesse o limite de quatro linhas e retorne do bloqueio. Altere janeiro para fevereiro com o dia 31 selecionado antes da mudança de mês. Verifique o avanço de uma faixa e o teste simultâneo de várias teclas. Nas confirmações de exclusão e formatação, alterne o foco e saia com Esc.
