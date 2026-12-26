# Concorrência

A interface, o áudio, a gravação, o relógio e a energia compartilham a tarefa do `loop()`. O restante roda em outros contextos:

| Contexto | Uso | Sincronização |
|---|---|---|
| Tarefa `leituraSD` | Montagem, listas, prévias e escritas do explorador | `CicloSD` publica o resultado com um atômico |
| Tarefa `perfilSD` | Exportar e importar `chorinho.json` | Resultado atômico |
| Tarefa `diagSD` | Uso do SPIFFS e do SD no diagnóstico | Indicador atômico de ocupado |
| Tarefa `discoUSB` | Abrir o cartão para o computador | Atômicos e contador de tarefas |
| Callbacks do USB | Leitura e escrita de setores | Mutex de `DiscoUsb` |
| Callbacks do NimBLE | Conexão, pareamento e fim da busca | Estados atômicos |

## Tarefas do cartão

`Cartao::executarEmSegundoPlano`, em [TarefaSD.h](../../src/services/armazenamento/TarefaSD.h), cria tarefas com 10.240 bytes de pilha e prioridade 1. A função recebida deve retornar normalmente, porque é o serviço que encerra a tarefa. O contexto precisa continuar válido até a publicação do resultado.

Um contador atômico é incrementado antes da criação, já que a tarefa pode terminar antes do retorno de `xTaskCreate`. `Cartao::operando()` consulta esse contador e informa se há alguma tarefa em execução, qualquer que seja o fluxo que a criou.

No explorador, a troca de dados segue esta sequência:

```mermaid
sequenceDiagram
    participant UI as Loop da interface
    participant C as CicloSD
    participant T as Tarefa leituraSD
    UI->>C: iniciar(operação)
    UI->>T: xTaskCreate
    loop A cada passagem
        UI->>C: consultar
        C-->>UI: Aguardar ou Exibir
    end
    T->>C: publicar(ok), com release
    UI->>C: consultar, com acquire
    C-->>UI: Sucesso, Falha ou Cancelada
```

O par `release` e `acquire` garante que a interface enxergue os dados completos do cartão ao receber o resultado. Antes disso, ela só pode desenhar o indicador de andamento, sem percorrer a lista.

## Posse do cartão

`Cartao` mantém um único volume e uma única pasta atual, sem mutex próprio. A exclusão depende de duas condições:

- Só uma ferramenta fica em primeiro plano.
- A interface não consulta os dados enquanto a tarefa trabalha.

O compartilhamento USB é a exceção com proteção explícita. O FAT local e o acesso MSC nunca ficam ativos juntos: cada um recusa a abertura se o outro estiver em uso. Ao criar um fluxo novo com o cartão, respeite essa posse.

O gravador e o reprodutor acessam o cartão em blocos curtos no próprio loop.

## Recursos compartilhados

| Recurso | Divisão |
|---|---|
| Alto-falante | Canal 0: prévia do volume. 1: diagnóstico. 2: avisos do relógio. 3: reprodutor |
| Microfone e alto-falante | Uso alternado. O gravador desliga o alto-falante ao abrir e o religa ao encerrar |
| RMT | Primeiro canal de transmissão: LED RGB. Canal 3: emissor IR |
| Controlador BLE | Preferência do usuário, teclado HID e busca se alternam. Teclado e busca guardam o estado anterior e o restauram ao fechar |
| Iluminação e LED | Dividem a mesma alimentação. Com o LED de alimentação aceso, a luz de fundo fica no máximo |
| Cartão SD | FAT local ou MSC pelo USB, nunca ambos |
| Cachorro animado | Um único sprite de 48 × 48 para a abertura e os indicadores de espera |
