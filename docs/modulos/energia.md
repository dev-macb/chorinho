# Energia

[Carga.h](../../include/core/energia/Carga.h) reúne os cálculos da bateria e [Inatividade.h](../../include/core/energia/Inatividade.h) decide quando apagar a tela. [Energia.cpp](../../src/services/sistema/Energia.cpp) lê o hardware e controla iluminação e LED.

## Medição da bateria

A placa não informa o estado de carga ao driver. O firmware mede a tensão pelo ADC e trata o resultado em etapas:

| Etapa | Regra |
|---|---|
| Amostra | Uma por segundo, válida entre 2.600 e 4.400 mV |
| Filtro | Mediana de três. Três falhas seguidas tornam a bateria indisponível |
| Nível | Linear entre 3.300 mV (0%) e 4.100 mV (100%) |
| USB ativo | Enumeração pelo computador, mantida por 500 ms após sumir |
| Nível oculto | Durante alimentação detectada e por 10 s depois |

O percentual é uma estimativa. A curva real de uma bateria de lítio não é linear, e o consumo do momento reduz a tensão medida.

## Indício de carga

`Tendencia` compara médias de cinco amostras, ou seja, de cinco segundos.

| Transição | Condição |
|---|---|
| Início | Alta de 30 mV sobre a referência |
| Continuidade | Uma alta de pelo menos 5 mV sobre o pico renova o prazo |
| Fim | Queda de 25 mV a partir do pico ou 18 médias sem alta relevante, cerca de 90 s |
| Nova referência | Média abaixo da referência ou mais de 12 médias sem alta |

Mudanças no brilho ou nas atividades registradas alteram o consumo e poderiam parecer carga. As atividades são áudio, microfone, cartão, Wi-Fi, BLE, IR e aviso. Uma mudança descarta a referência e suspende a medição por 10 segundos, sem limpar um indício ativo. A entrada ou saída do USB reinicia a detecção.

`Carga::Confirmada` só aparece se o driver informar a carga. Um carregador sem dados não conta como USB ativo e depende do indício.

## Tela e inatividade

`Inatividade::atualizar` devolve um evento por passagem:

| Evento | Efeito |
|---|---|
| `Normal` | A entrada segue para o restante do ciclo |
| `Apagar` | O painel entra em repouso |
| `Acordar` | O painel volta. A tecla que acordou não é repassada |
| `Ignorar` | Tela apagada ou tecla do despertar ainda pressionada |

Apenas o painel entra em repouso. A CPU continua ativa e os serviços seguem em segundo plano. Um aviso do relógio mantém a tela acesa.

## LED e iluminação

O GPIO38 alimenta a luz de fundo e o LED RGB. Por isso, com alimentação detectada, a iluminação vai ao máximo para manter o LED verde. O brilho configurado é preservado no M5GFX e volta depois, ou a luz se apaga se o painel estiver em repouso.

| Prioridade | Cor | Condição |
|---|---|---|
| 1 | Verde | Alimentação detectada |
| 2 | Azul | Envio IR, ainda não acionado por nenhuma tela |
| 3 | Vermelho | Simulação de script |

A cor é reenviada a cada 250 ms por `neopixelWrite`, porque o M5Unified não implementa a escrita desse LED na versão usada do ESP-IDF.
