# Referência técnica dos módulos

Este documento explica como cada funcionalidade está implementada, com seus limites e pontos de extensão. O uso de cada tela está no [manual](manual.md) e a visão geral, na [arquitetura](arquitetura.md).

| Funcionalidade | Regras em `include/core` | Serviço em `src/services` | Tela em `src/ui/telas` |
|---|---|---|---|
| [Bloqueio](#bloqueio-e-notificações) | `bloqueio` | — | `bloqueio` |
| [Relógio](#relógio-e-avisos) | `relogio` | `sistema/Tempo`, `sistema/Relogio.h` | `relogio` |
| [Energia](#energia) | `energia` | `sistema/Energia` | `configuracoes`, `menu` |
| [Configurações](#configuração-e-perfil) | `sistema/Ajuste.h`, `sistema/Sistema.h` | `sistema/Ajustes`, `armazenamento/PerfilSD` | `configuracoes`, `menu` |
| [Cartão SD](#cartão-sd) | `armazenamento` | `armazenamento/Cartao`, `TarefaSD` | `explorador` |
| [Transferências USB](#transferências-usb) | — | `armazenamento/DiscoUsb` | `transferencias` |
| [Prévia e simulação](#prévia-e-simulação-de-scripts) | `armazenamento/Leitor.h`, `teclado/Simulacao.h` | `armazenamento/Cartao` | `explorador` |
| [Reprodutor](#reprodutor-de-áudio) | `audio/Wav.h`, `audio/Mp3.h` | `audio` | `explorador` |
| [Gravador](#gravador) | `audio/Captura.h` | `armazenamento/Cartao` | `gravador` |
| [Rádios](#rádios) | `conectividade/Radio.h` | `conectividade/Conectividade` | `configuracoes` |
| [Teclado HID](#teclado-hid) | `teclado/Teclado.h` | `conectividade/TecladoUsb`, `TecladoBle` | `teclado` |
| [Busca BLE](#busca-ble) | — | `conectividade/BuscaBle` | `bluetooth` |
| [Infravermelho](#infravermelho) | `conectividade/Infravermelho.h` | `conectividade/Infravermelho` | `infravermelho` |
| [Diagnóstico](#diagnóstico) | `sistema/Diagnostico.h` | `sistema/Diagnostico` | `diagnostico` |

## Bloqueio e notificações

- [Disfarce.h](../include/core/bloqueio/Disfarce.h) controla a entrada, a saída e o tempo da animação. O tempo para durante os avisos e com a tela apagada.
- [Notificacoes.h](../include/core/bloqueio/Notificacoes.h) mantém a pilha de seis notificações e escolhe a próxima cena.
- [Chorinho.h](../include/core/bloqueio/Chorinho.h) move o cachorro e os objetos em passos de 40 ms. Cada cena tem entrada, ciclo e saída.
- [Cena.h](../src/ui/telas/bloqueio/Cena.h) desenha em uma grade de 120 × 67 pontos, ampliada duas vezes. `Bloqueio.cpp` envia só os trechos alterados.

A próxima cena é a notificação nova mais recente. Em seguida vêm a bateria baixa, a cada duas cenas, e a que espera há mais tempo. Uma cena termina após dez segundos, quando a função deixa de estar ativa ou quando chega outra notificação, sempre no fim do ciclo. Sem notificações, o cachorro sorteia entre passear, farejar, olhar para o lado e cochilar.

A bateria baixa entra em 15% e sai em 20% ou com carga confirmada. Uma leitura indisponível, comum com USB conectado, mantém o estado anterior.

O bloqueio não é uma proteção de acesso: G0 libera o aparelho sem senha.

## Relógio e avisos

[Tempo.h](../include/core/relogio/Tempo.h) contém o `Motor`, com três alarmes, cronômetro, temporizador e Pomodoro. As contagens usam o temporizador monotônico do ESP32, portanto não mudam quando a hora é ajustada. Os alarmes comparam a hora do sistema a cada 500 ms e disparam uma vez por dia.

| Item | Limite ou padrão |
|---|---|
| Ano aceito | A partir de 2020, até 2037 ou 2099 conforme o `time_t` |
| Alarme | 07:00, todos os dias, desligado |
| Soneca | 5 minutos |
| Temporizador | Padrão de 5 minutos, até 23:59:59 |
| Pomodoro | Padrão de 20 minutos, de 1 a 90 |
| Tom dos avisos | 784 Hz a cada segundo, por até 20 s. No Pomodoro, 2 s |

Avisos simultâneos formam uma fila por prioridade: alarmes 1 a 3, temporizador e Pomodoro. O do Pomodoro fecha sozinho após cinco segundos. Com o microfone ativo, o aviso é apenas visual.

Salvar um alarme cancela sua soneca. Se o horário salvo for o minuto atual, ele só toca na próxima ocorrência.

## Energia

[Carga.h](../include/core/energia/Carga.h) reúne os cálculos e [Energia.cpp](../src/services/sistema/Energia.cpp) lê o hardware.

| Etapa | Regra |
|---|---|
| Amostra | Uma por segundo, válida entre 2.600 e 4.400 mV |
| Filtro | Mediana de três. Três falhas seguidas tornam a bateria indisponível |
| Nível | Linear entre 3.300 mV (0%) e 4.100 mV (100%) |
| USB ativo | Enumeração pelo computador, mantida por 500 ms após sumir |
| Nível oculto | Durante alimentação detectada e por 10 s depois |
| Início do indício de carga | Alta de 30 mV entre médias de cinco amostras |
| Fim do indício de carga | Queda de 25 mV a partir do pico ou 18 médias sem alta relevante |
| Estabilização | Mudanças de brilho ou de atividade descartam a referência e suspendem a medição por 10 s |

`Carga::Confirmada` só aparece se o driver informar a carga. Um carregador sem dados não conta como USB ativo e depende do indício.

**Tela.** [Inatividade.h](../include/core/energia/Inatividade.h) decide quando apagar. O painel entra em repouso, mas a CPU continua ativa. A tecla que acorda a tela é ignorada até ser solta.

**LED.** A prioridade é verde para alimentação detectada, azul para envio IR e vermelho para simulação. Hoje nenhuma tela aciona o azul. Com alimentação detectada, a iluminação vai ao máximo porque divide a alimentação com o LED. O brilho configurado é preservado e volta depois.

## Configuração e perfil

[Perfil.h](../include/config/Perfil.h) define os campos, os padrões e a função `valido`. [PerfilJson.h](../include/config/PerfilJson.h) lê e escreve o formato, usado tanto na NVS quanto no cartão. Os campos e limites estão no [manual](manual.md#configurações-no-cartão-sd).

A leitura é estrita. Recusa versão diferente de 1, campos ausentes ou desconhecidos fora de `extras`, tipos errados, mais de cinco níveis, conteúdo após o JSON e textos acima de 2.048 bytes. Chaves desconhecidas dentro de `extras` são preservadas.

**Exportação** ([PerfilSD.cpp](../src/services/armazenamento/PerfilSD.cpp)):

1. Recusa se `chorinho.tmp` ou `chorinho.bak` existirem.
2. Cria `/audio` e `/scripts`, se necessário.
3. Grava `chorinho.tmp` e confere o conteúdo.
4. Renomeia o arquivo atual para `.bak`, o temporário para `.json` e remove o `.bak`.

**Importação:** lê, valida, grava na NVS e reinicia o aparelho.

`Ajuste` guarda o valor salvo e o valor em edição de brilho e volume, o que permite prévia e cancelamento. `Sistema` é a máquina de estados de Energia, Armazenamento e Data e Hora.

Para acrescentar um campo ao perfil, altere `Perfil`, `valido`, `ler` e `escrever`. Torne-o opcional na leitura para aceitar perfis anteriores, atualize [chorinho.json](chorinho.json) e acrescente casos aos testes de perfil.

## Cartão SD

[Cartao.cpp](../src/services/armazenamento/Cartao.cpp) concentra a montagem em `/sd`, a listagem e as operações de arquivo.

- **Listagem.** O diretório é lido inteiro a cada página, mas só quatro entradas ficam na memória. A ordenação põe pastas primeiro e trata letras acentuadas do português. Filtros limitam a lista a áudio ou scripts.
- **Nomes.** `erroNome` recusa caracteres inválidos no FAT, espaços nas pontas, ponto final e nomes acima de 255 bytes. Pastas respeitam 32 níveis e 255 bytes de caminho.
- **Cópia.** Blocos de 8 KiB, com criação exclusiva do destino. Um arquivo existente nunca é sobrescrito, e o tamanho é conferido ao final.
- **Mover.** Renomeia no mesmo volume, após um segundo para cancelar.
- **Excluir.** Aceita arquivos e pastas vazias.
- **Formatar.** Recria o volume como FAT ou FAT32 e monta novamente.

Pastas não podem ser copiadas nem movidas.

[NavegacaoExplorador.h](../include/core/armazenamento/NavegacaoExplorador.h) decide os destinos e [Explorador.cpp](../src/ui/telas/explorador/Explorador.cpp) os executa, para quatro modos: arquivos, áudio, scripts e formatação. [TarefaSD](../src/services/armazenamento/TarefaSD.cpp) executa uma operação por vez.

| Operação | Indicador | Esc |
|---|---|---|
| Leitura | Após 120 ms | Sai quando a leitura terminar |
| Montagem | Imediato, pelo tempo mínimo `leituraMs` | Sai quando a montagem terminar |
| Transferência | Imediato, com progresso | Cancela até a finalização |
| Salvar nome e excluir | Após 120 ms | Ignorado |
| Formatar | Imediato | Ignorado |

Na transferência, um único inteiro atômico guarda o progresso e o cancelamento. Assim, Esc e a conclusão não podem vencer ao mesmo tempo.

**Memória interna.** [Interno.cpp](../src/services/armazenamento/Interno.cpp) monta o SPIFFS apenas para consultar o uso, sem formatar.

## Transferências USB

[DiscoUsb.cpp](../src/services/armazenamento/DiscoUsb.cpp) entrega o cartão ao computador como disco de setores de 512 bytes. `Cartao::AcessoUsb` abre o cartão sem montar o FAT e recusa a abertura se o volume local estiver em uso. A recíproca também vale.

A sessão termina quando o computador ejeta a unidade ou pelo **Esc → Enter** no aparelho. Nos dois casos, o serviço sincroniza o cartão antes de liberá-lo. Se a sincronização falhar no encerramento manual, a tela avisa. Encerrar no aparelho sem desmontar no computador pode perder dados ainda em cache.

## Prévia e simulação de scripts

[Leitor.h](../include/core/armazenamento/Leitor.h) reconhece os formatos pela extensão e lê o texto em páginas de 7 linhas por 37 colunas. Só a página atual fica na memória, junto com os inícios de até 256 páginas. Texto que não seja UTF-8 válido é recusado. Imagens têm limite de 2 MiB, e o cabeçalho BMP é conferido antes de decodificar.

**BadUSB** e **BadBLE** são simulações visuais. O firmware mostra o arquivo de `/scripts` e destaca uma linha a cada 900 ms. Não interpreta os comandos e não envia teclas, cliques ou pacotes. **SpamBLE** não tem implementação.

## Reprodutor de áudio

[Reprodutor.cpp](../src/services/audio/Reprodutor.cpp) lê blocos de até 50 ms, alternando dois buffers, e mantém até dois na fila do alto-falante.

- **WAV:** PCM sem compressão, 8 ou 16 bits, mono ou estéreo, de 8 a 48 kHz. O leitor valida os blocos RIFF e ignora os desconhecidos.
- **MP3:** decodificado pelo `dr_mp3`. Sem duração no arquivo, o progresso usa a posição de leitura.

O reprodutor não avança para a próxima faixa nem permite buscar um ponto.

## Gravador

[Gravador.cpp](../src/ui/telas/gravador/Gravador.cpp) captura PCM mono de 16 bits a 16 kHz em blocos de 512 amostras. O espectro usa uma FFT de 256 pontos agrupada em 28 barras e atualiza no máximo a cada 60 ms.

O arquivo recebe o nome `REC_` com oito dígitos hexadecimais sorteados e é criado sem sobrescrever outro. O cabeçalho é regravado com o tamanho final ao encerrar. Se a energia cair antes disso, o arquivo fica sem o tamanho final e o reprodutor não o abre. A gravação para sozinha perto de 2 GiB, e um arquivo sem áudio é removido.

## Rádios

[Conectividade.cpp](../src/services/conectividade/Conectividade.cpp) liga e desliga o Wi-Fi em modo estação e o controlador BLE. A regra de `alternar` aplica a mudança, grava a preferência e desfaz a mudança se a gravação falhar.

Ligar um rádio não inicia busca nem conexão. Não há credenciais de Wi-Fi no firmware.

## Teclado HID

[Teclado.h](../include/core/teclado/Teclado.h) mantém uma sessão comum para USB e Bluetooth, com relatórios de oito bytes: modificadores e até seis teclas. A sessão exige que todas as teclas sejam soltas antes de ativar o envio, para não transmitir a tecla que abriu a tela. Fn transforma as setas físicas e Esc nos códigos correspondentes.

**USB.** Considera conectado quando o computador enumerou o dispositivo e não o suspendeu.

**Bluetooth.** [TecladoBle.cpp](../src/services/conectividade/TecladoBle.cpp) anuncia **Chorinho** como teclado HID, com uma conexão por vez. Exige criptografia, autenticação e vínculo. O pareamento passa por estes estados:

```mermaid
stateDiagram-v2
    [*] --> Anunciando
    Anunciando --> Pareando: conexão aberta
    Pareando --> DigitarCodigo
    Pareando --> MostrarCodigo
    Pareando --> CompararCodigo
    DigitarCodigo --> Pareando: código enviado
    CompararCodigo --> Pareando: resposta enviada
    MostrarCodigo --> Preparando: autenticado
    Pareando --> Preparando: autenticado
    Preparando --> Pronto: dispositivo se inscreve
    Pronto --> Anunciando: desconexão
    Pareando --> FalhaPareamento
    FalhaPareamento --> Pareando: nova conexão
```

A serial registra as etapas com o prefixo `BLE:`, sem os códigos de pareamento.

## Busca BLE

[BuscaBle.cpp](../src/services/conectividade/BuscaBle.cpp) faz uma busca passiva de cinco segundos, com até 32 resultados. Ordena pelo sinal e troca caracteres de controle nos nomes por espaço. Não envia pedidos nem conecta. O rádio volta ao estado anterior ao final.

## Infravermelho

O envio segue os protocolos NEC e NEC estendido, com portadora de 33% de ciclo ativo e um quadro por confirmação.

- [Infravermelho.h do core](../include/core/conectividade/Infravermelho.h) contém o formulário, a validação hexadecimal, o codificador de 34 pulsos e o estado do emissor. O codificador acrescenta o complemento do comando e, no NEC clássico, o do endereço.
- [Infravermelho.cpp do serviço](../src/services/conectividade/Infravermelho.cpp) carrega o quadro inteiro na memória do canal 3 do RMT e consulta os bits de conclusão e erro no loop. Não depende de interrupção nem de tarefa bloqueada.

| Função do serviço | Contrato |
|---|---|
| `iniciar()` | Configura o RMT. Uma falha marca o emissor como indisponível e não impede o boot |
| `emissor()` | Disponibilidade, estado e motivo da falha |
| `transmitir(codigo)` | Inicia um quadro. O retorno indica se a emissão começou |
| `atualizar()` | Deve ser chamada no loop. Encerra em erro ou após 150 ms |
| `cancelar()` | Para o canal se o quadro ainda estiver em envio |

**Enviado** indica que o RMT terminou o quadro. O driver não mede a luz do LED nem recebe resposta do aparelho. As grades de TV, som e ar-condicionado aguardam perfis de aparelhos e não transmitem. Referência: [driver RMT do ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/v4.4.8/esp32s3/api-reference/peripherals/rmt.html).

## Diagnóstico

[Diagnostico.h](../include/core/sistema/Diagnostico.h) controla os seis testes, e o [serviço](../src/services/sistema/Diagnostico.cpp) lê os discos em segundo plano e emite o tom de 880 Hz por 180 ms. O volume do canal é restaurado depois. Os testes não alteram preferências nem gravam no cartão.

**Configurações → Sobre** mostra versão, CPU, heap e flash, lidos ao abrir a tela.

## Registros na serial

A 115200 baud, o firmware informa a versão, a placa e o tamanho da tela no boot, as falhas de NVS, rádio e IR, as mudanças de carga (`Energia:`) e as etapas do Bluetooth (`BLE:`). Não aceita comandos. A variante de medição acrescenta as linhas `UI`, `UI_T` e `UI_H`, descritas em [desempenho](desempenho.md).
