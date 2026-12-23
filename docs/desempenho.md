# Desempenho da interface

## Compilar e capturar

No PowerShell, na raiz de `chorinho`, compile a variante de diagnóstico e identifique a porta do Cardputer.

```powershell
.\chorinho.cmd medir
.\chorinho.cmd portas
```

O primeiro comando gera `.pio/build/cardputer_metricas/firmware.bin` sem gravar a placa. Para coletar dados reais, a placa precisa estar executando essa variante. A compilação habitual com `.\chorinho.cmd compilar` não inclui o coletor. As duas variantes usam os mesmos parâmetros de placa e bibliotecas.

Feche outros monitores da mesma porta. No exemplo, substitua `COM7` pela porta identificada. A captura dura 60 segundos e produz um CSV por tela, ordenado pelo tempo total de desenho.

```powershell
.\.venv\Scripts\python.exe scripts/metricas_ui.py --porta COM7 --segundos 60 | Set-Content -Encoding utf8 metricas.csv
```

Para resumir um log serial UTF-8 já salvo, execute o mesmo programa com `--arquivo`.

```powershell
.\.venv\Scripts\python.exe scripts/metricas_ui.py --arquivo sessao.log
```

A transmissão é feita a 115200 baud. O firmware encerra uma janela a cada cinco segundos ou quando outra tela é desenhada. A primeira janela pode incluir tempo anterior à conexão. Para comparar duas versões, abra a captura antes de entrar na tela de interesse, repita a mesma sequência e saia da tela alguns segundos antes do fim da captura. Use uma sessão por arquivo.

## Interpretar o CSV

| Coluna | Interpretação |
|---|---|
| `periodo_us` | Tempo acumulado de permanência nas janelas recebidas, incluindo ociosidade |
| `completas`, `parciais` | Quantidade de desenhos integrais e de regiões independentes |
| `total_us` | Soma das durações dos desenhos medidos |
| `media_us`, `pico_us` | Tempo médio por desenho e maior duração observada |
| `hz` | Desenhos por segundo de permanência na tela |
| `ocupacao_pct` | Porcentagem do período dentro dos trechos medidos |
| `maior_heap_usado_B` | Maior valor amostrado de heap total menos heap livre |
| `min_heap_livre_B` | Menor quantidade amostrada de heap livre |

O relatório soma tempos e contagens antes de calcular as taxas. Uma tela parada pode ter frequência zero. Uma atualização da barra de status e uma atualização do conteúdo são dois desenhos se ocorrerem em escopos separados. A frequência indica atividade do firmware, sem medir a taxa física do painel. Para comparar telas com tempos de permanência diferentes, use a ocupação e o pico junto com o total.

O tempo é decorrido em microssegundos e pode incluir espera pelo display ou interrupções. A ocupação não mede utilização de CPU. A coleta de heap usa `ESP.getHeapSize()` e `ESP.getFreeHeap()` na entrada da tela e aproximadamente a cada 250 ms. Inclui outras tarefas do sistema e pode perder alocações muito curtas. Para investigar retenção de memória, repita a mesma navegação e compare o heap ao retornar à mesma tela.

## Transporte e extensão

Cada janela gera três linhas com o mesmo identificador. O script ignora outros logs e avisa sobre descartes e grupos incompletos.

```text
UI,id,tela,periodo_us,completas,parciais
UI_T,id,total_us,media_us,pico_us,hz_x100,ocupacao_pct_x100
UI_H,id,maior_heap_usado_B,ultimo_heap_livre_B,min_heap_livre_B,descartes_acumulados
```

A fila fixa guarda quatro janelas. Se estiver cheia, o firmware descarta a nova janela e incrementa o contador. As linhas saem fora do trecho cronometrado, uma por passagem do loop quando há espaço. A coleta tem custo próprio, mesmo com o monitor fechado. As telas usam identificadores estáticos sem nomes de arquivos, texto digitado ou códigos de pareamento.

O coletor em `include/core/interface/MetricasUI.h` pertence ao loop da interface. Use os escopos de `src/ui/Desempenho.h` somente nessa tarefa. O escopo externo absorve desenhos aninhados, incluindo rolagem inicial, ícones e componentes. Mantenha os nomes de tela curtos, sem vírgulas e com duração estática.

## Roteiro de comparação

1. Observe o carrossel parado e depois navegue pelos submenus, incluindo uma linha com rolagem.
2. Abra uma lista do SD. Mova o foco dentro da página e depois atravesse o limite da página.
3. Compare a reprodução de áudio com o monitor do gravador e o cronômetro, usando o mesmo período em cada tela.
4. Entre no bloqueio, volte ao menu e confira os picos de desenho e os mínimos de heap. Repita a sequência para observar variações.
