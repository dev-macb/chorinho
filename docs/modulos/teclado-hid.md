# Teclado HID

O teclado físico do Cardputer pode digitar em outro dispositivo por USB ou Bluetooth. [Teclado.h](../../include/core/teclado/Teclado.h) mantém uma sessão comum aos dois transportes.

## Relatório

Cada relatório tem oito bytes, no formato padrão de teclado HID:

| Byte | Conteúdo |
|---|---|
| 0 | Modificadores |
| 1 | Reservado |
| 2 a 7 | Até seis teclas simultâneas |

O computador interpreta os códigos conforme o layout configurado nele. Com Fn, `;` `,` `.` `/` viram setas e a crase vira Esc. O significado dessas teclas permanece até que elas sejam soltas, mesmo que Fn seja solto antes.

## Sessão

| Estado | Significado |
|---|---|
| `Fechado` | Tela do teclado fechada |
| `Falha` | O transporte não iniciou |
| `Desconectado` | Sem computador ou dispositivo pronto |
| `AguardandoSoltar` | Conectado, à espera de todas as teclas soltas |
| `Ativo` | Envia relatórios |

A passagem por `AguardandoSoltar` evita transmitir a tecla que abriu a tela. Ao suspender ou sair, um relatório vazio solta as teclas no outro dispositivo. Durante um aviso do relógio, o envio pausa da mesma forma.

## USB

A interface HID é registrada desde a inicialização, mas só envia com a tela aberta. O transporte considera conectado quando o computador enumerou o dispositivo e não o suspendeu.

## Bluetooth

[TecladoBle.cpp](../../src/services/conectividade/TecladoBle.cpp) anuncia **Chorinho** como teclado HID, com uma conexão por vez. Exige criptografia, autenticação e vínculo. Uma conexão que termine sem autenticação é encerrada.

O método de pareamento é negociado entre os dois dispositivos, porque o Cardputer declara ter teclado e tela:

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

Os callbacks do NimBLE mudam o estado em outra tarefa. As respostas do usuário só são aceitas se o estado ainda for o esperado, para que uma confirmação atrasada não atinja outra conexão.

No bloqueio, uma conexão pronta é mantida com o envio suspenso, e novas conexões são recusadas. Um pareamento em andamento é encerrado.

A serial registra as etapas com o prefixo `BLE:`, sem os códigos de pareamento.
