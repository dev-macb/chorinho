# Relógio e avisos

[Tempo.h](../../include/core/relogio/Tempo.h) contém o `Motor`, com três alarmes, cronômetro, temporizador e Pomodoro. [Tempo.cpp](../../src/services/sistema/Tempo.cpp) fornece o tempo, grava os alarmes e toca os avisos.

## Fontes de tempo

| Uso | Fonte | Consequência |
|---|---|---|
| Contagens e sonecas | `esp_timer_get_time`, monotônico, em milissegundos de 64 bits | Não mudam quando a hora é ajustada |
| Alarmes | Hora do sistema, consultada a cada 500 ms | Só disparam com hora válida |

Uma `Contagem` guarda o instante de início e o tempo acumulado. Pausar soma o trecho em andamento ao acumulado, portanto não há contador a incrementar e um atraso no loop não gera erro.

A hora é válida entre 2020 e 2037 ou 2099, conforme o tamanho de `time_t`. Sem hora válida, o editor usa a data de compilação como ponto de partida.

## Alarmes

Um alarme ocupa quatro bytes: hora, minutos, dias da semana em um mapa de bits e estado. Ele dispara quando a hora e o minuto coincidem com um dia marcado. O dia do último disparo fica registrado, o que limita o alarme a uma ocorrência por dia.

Salvar um alarme cancela sua soneca. Se o horário salvo for o minuto atual, ele só toca na próxima ocorrência.

| Item | Limite ou padrão |
|---|---|
| Alarme | 07:00, todos os dias, desligado |
| Soneca | 5 minutos |
| Temporizador | Padrão de 5 minutos, até 23:59:59 |
| Pomodoro | Padrão de 20 minutos, de 1 a 90 |

## Avisos

Cada aviso é um bit em `Motor::avisos`. Avisos simultâneos são atendidos por prioridade: alarmes 1 a 3, temporizador e Pomodoro. O do Pomodoro fecha sozinho após cinco segundos.

O tom tem 784 Hz e 220 ms, repetido a cada segundo no canal 2 do alto-falante. Ele dura até 20 segundos, ou 2 no Pomodoro. Com o microfone ativo ou o volume em zero, o aviso é apenas visual.

## Gravação

Os alarmes e a duração do Pomodoro ficam na chave `relogio_v1`, em um bloco de 16 bytes. O bloco de 20 bytes das versões com pausas, que tinha quatro alarmes, é convertido na leitura. O quarto alarme é descartado.
