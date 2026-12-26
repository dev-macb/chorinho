# Arquitetura

O Chorinho é um monólito modular em C++ sobre Arduino-ESP32. Um loop cooperativo cuida da interface e da maior parte dos serviços. Tarefas do FreeRTOS entram apenas nas operações demoradas do cartão. Este documento descreve como o firmware funciona hoje. As mudanças previstas estão no [plano de refatoração](plano-arquitetura.md) e os detalhes de cada módulo, na [referência técnica](referencia.md).

## Camadas

```mermaid
flowchart TD
    main["main.cpp<br/>setup e loop"] --> app
    app["app<br/>ciclo principal e eventos globais"] --> ui
    ui["ui<br/>telas, componentes, tema e layout"] --> services
    services["services<br/>hardware, sistema de arquivos e tarefas"] --> config
    config["config<br/>perfil, validação, JSON e NVS"] --> core
    core["core<br/>regras puras, testáveis sem a placa"]
```

Cada camada usa apenas as que estão abaixo dela, e pode pular níveis. [verificar_camadas.py](../scripts/verificar_camadas.py) recusa inclusões no sentido contrário.

| Camada | Local | Conteúdo |
|---|---|---|
| `app` | `src/app` | [Aplicacao](../src/app/Aplicacao.cpp) lê o teclado, encaminha ações e escolhe a tela. [EventosGlobais](../src/app/EventosGlobais.cpp) trata bloqueio, avisos, inatividade, energia e cabeçalho |
| `ui` | `src/ui` | Uma pasta por tela em `telas`, peças reutilizáveis em `componentes`, medidas em `Layout.h`, cores em `Tema.h` |
| `services` | `src/services` | `armazenamento`, `audio`, `conectividade` e `sistema` |
| `config` | `include/config`, `src/config` | [Perfil](../include/config/Perfil.h) e seus limites, [formato JSON](../include/config/PerfilJson.h), [gravação na NVS](../src/config/Preferencias.cpp) e [identificação do firmware](../include/config/Firmware.h) |
| `core` | `include/core` | Máquinas de estado, validações, formatos e cálculos, sem acesso ao hardware |

`include/third_party` guarda o `dr_mp3`, fora das camadas.

O padrão mais comum separa **decisão** e **efeito**. O `core` recebe o estado e uma ação e devolve um comando. A tela ou o serviço executa o comando. Assim, a navegação do explorador, o painel do relógio, o formulário IR, a sessão HID e a detecção de carga são testados no computador.

## Inicialização

`setup()`, em [main.cpp](../src/main.cpp), executa nesta ordem:

1. `M5Cardputer.begin` com o teclado ativo e a rotação da tela.
2. Serial a 115200 baud e registro do teclado HID.
3. `Config::iniciar` lê o perfil da NVS. Um perfil ausente ou inválido resulta nos padrões.
4. `Ajustes::iniciar` aplica brilho e volume.
5. `Conectividade::iniciar` reaplica o estado salvo de cada rádio.
6. `Infravermelho::iniciar` configura o RMT.

Falhas de NVS, rádio e IR são registradas na serial e não impedem o boot. O cartão SD não é montado na inicialização.

A abertura roda dentro do `loop()` e calcula a etapa pelo tempo decorrido, sem esperas bloqueantes. Ela dura 2.960 ms: 760 ms de banner, com uma inversão de cores de 130 ms, e duas voltas do cachorro de 1.100 ms cada. Ao terminar, `Aplicacao::iniciar` carrega a inatividade e os alarmes e abre o menu ou o bloqueio.

## Ciclo principal

Cada passagem do `loop()` atualiza o M5Cardputer, chama `Aplicacao::atualizar` e espera 5 ms. A espera sobe para 20 ms com a tela apagada, desde que não haja teclado HID, microfone, áudio ou envio IR ativos.

`EventosGlobais::atualizar` sempre roda primeiro e decide o que o restante do ciclo pode fazer:

```mermaid
flowchart TD
    A["Relógio, carga e inatividade"] --> B{"Resultado"}
    B -->|Menu| C["Atualiza a ferramenta aberta,<br/>lê o teclado e trata a ação"]
    B -->|SegundoPlano| D["Atualiza as ferramentas<br/>sem desenhar"]
    B -->|Consumido| E["Encerra o ciclo"]
    B -->|Restaurar| F["Recompõe a tela<br/>e sincroniza a tecla"]
```

| Resultado | Quando ocorre |
|---|---|
| `Menu` | Uso normal |
| `SegundoPlano` | Tela apagada fora do bloqueio ou aviso do relógio visível |
| `Consumido` | Bloqueio ativo, tecla do desbloqueio ainda pressionada ou tela apagada durante o bloqueio |
| `Restaurar` | Saída do bloqueio, fim de um aviso ou tela reacesa |

Os avisos do relógio têm prioridade sobre o bloqueio, e o bloqueio tem prioridade sobre o menu. Com a tela apagada, a primeira tecla só reacende o painel.

### O que cada interrupção afeta

| Atividade | Entrada no bloqueio | Aviso do relógio | Tela apagada |
|---|---|---|---|
| Áudio | Pausa | Continua, com o tom do aviso | Continua |
| Gravação | Encerra e salva | Continua, com aviso sem som | Continua |
| Teclado USB | Fecha | Pausa o envio | Continua conectado |
| Teclado Bluetooth | Suspende se conectado, senão fecha | Pausa o envio | Continua conectado |
| Busca BLE | Continua sem desenhar | Continua sem desenhar | Continua |
| Envio IR | Cancela | Continua | Continua |
| Simulação de script | Para | Continua | Continua |
| Tarefa do SD | Continua. O resultado é consumido ao voltar | Continua | Continua |
| Transferências USB | Continua | Continua | Continua |

## Entrada e navegação

`lerTeclado` converte o estado físico em uma `Menu::Acao`. Uma ação só é tratada quando difere da anterior, portanto manter a tecla pressionada não repete o comando no menu.

`Menu::Estado` guarda a navegação em uma pilha de três níveis: carrossel, submenu e os submenus USB e Bluetooth. Cada nível mantém a própria seleção, o que preserva o foco ao voltar.

A ação segue para a primeira ferramenta aberta, nesta ordem: Relógio, Gravador, Diagnóstico, Enumeração BLE, Transferências, Explorador e Configurações. Sem ferramenta aberta, ela age sobre o menu.

Três fluxos leem o teclado diretamente, porque precisam de caracteres ou de teclas simultâneas: teclado HID, editor de nomes do explorador e infravermelho.

### Contrato informal das telas

Ainda não existe um registro de telas. Cada uma expõe funções em seu namespace, e `Aplicacao.cpp` as chama em sequência:

| Função | Papel |
|---|---|
| `abrir()`, `aberto()` ou `aberta()` | Entrada e consulta do estado |
| `tratar(Acao)` | Processa a ação. `true` pede o redesenho completo |
| `atualizar()` ou `verificar(visivel)` | Trabalho periódico. Com `visivel` falso, não pode desenhar |
| `desenhar()` | Desenho completo da área de conteúdo |

A navegação ainda identifica destinos pela posição no menu, por exemplo `categoria() == 2 && linha() == 3`. Ao mudar a ordem de um item, revise os métodos `...Selecionado()` de [MenuPrincipal.h](../include/core/interface/MenuPrincipal.h) e os ícones correspondentes.

## Concorrência

A interface, o áudio, a gravação, o relógio e a energia compartilham a tarefa do `loop()`. O restante roda em outros contextos:

| Contexto | Uso | Sincronização |
|---|---|---|
| Tarefa `leituraSD` | Montagem, listas, prévias e escritas do explorador | `CicloSD` publica o resultado com um atômico |
| Tarefa `perfilSD` | Exportar e importar `chorinho.json` | Resultado atômico |
| Tarefa `diagSD` | Uso do SPIFFS e do SD no diagnóstico | Indicador atômico de ocupado |
| Tarefa `discoUSB` | Abrir o cartão para o computador | Atômicos e contador de tarefas |
| Callbacks do USB | Leitura e escrita de setores | Mutex de `DiscoUsb` |
| Callbacks do NimBLE | Conexão, pareamento e fim da busca | Estados atômicos |

As tarefas do cartão são criadas por `Cartao::executarEmSegundoPlano`, com 10.240 bytes de pilha e prioridade 1. O serviço encerra a tarefa quando a função retorna. `Cartao::operando()` informa se há alguma em execução.

**Posse do cartão.** `Cartao` mantém um único volume e uma única pasta atual, sem mutex próprio. A exclusão depende de haver só uma ferramenta em primeiro plano e de a interface não consultar os dados enquanto a tarefa trabalha. O compartilhamento USB é a exceção com proteção explícita: o FAT local e o acesso MSC nunca ficam ativos juntos. Ao criar um fluxo novo com o cartão, respeite essa posse. Um dono único para a montagem faz parte da etapa 3 do plano.

O gravador e o reprodutor acessam o cartão em blocos curtos no próprio loop. Um cartão lento pode atrasar a interface nesses casos.

## Recursos compartilhados

| Recurso | Divisão |
|---|---|
| Alto-falante | Canal 0: prévia do volume. 1: diagnóstico. 2: avisos do relógio. 3: reprodutor |
| Microfone e alto-falante | Uso alternado. O gravador desliga o alto-falante ao abrir e o religa ao encerrar |
| RMT | Canal 0: LED RGB. Canal 3: emissor IR |
| Controlador BLE | Preferência do usuário, teclado HID e busca se alternam. Teclado e busca guardam o estado anterior e o restauram ao fechar |
| Iluminação e LED | Dividem a mesma alimentação. Com o LED de alimentação aceso, a luz de fundo fica no máximo |
| Cartão SD | FAT local ou MSC pelo USB, nunca ambos |
| Cachorro animado | Um único sprite de 48 × 48 para a abertura e os indicadores de espera |

## Persistência

| Dado | Local | Observações |
|---|---|---|
| Perfil | NVS, espaço `chorinho`, chave `perfil` | JSON de até 2.048 bytes, o mesmo formato do cartão |
| Alarmes e foco do Pomodoro | NVS, espaço `chorinho`, chave `relogio_v1` | Bloco binário de 16 bytes. Migra o formato antigo de 20 bytes |
| Ajustes antigos | NVS, chaves `brilho`, `volume`, `inatividade`, `wifi` e `ble` | Lidos somente enquanto `perfil` não existir |
| Cópia do perfil | `/chorinho.json` no SD | Exportação e importação manuais |
| Áudio, scripts e arquivos | SD | `/audio` e `/scripts` |
| Vínculos Bluetooth | NVS, mantida pelo NimBLE | Fora do espaço `chorinho` |

`Config::alterar` é o caminho para mudar o perfil: copia o atual, aplica a mudança, valida, grava e só então troca o perfil em uso. Uma falha de gravação preserva o valor anterior. **Restaurar padrões** limpa todo o espaço `chorinho`.

Hora do sistema, contagens, sonecas e sessões ficam na RAM. O SPIFFS é apenas consultado.

## Desenho

A tela é desenhada diretamente, sem buffer de 240 × 135. Só três recursos usam memória de imagem: o cachorro animado, a prévia de imagens (224 × 96 em 8 bits) e a cena do bloqueio (dois quadros de 120 × 67 em 4 bits). As demais telas redesenham só o que mudou. As regras estão no [guia da interface](interface.md) e a medição, em [desempenho](desempenho.md).

## Tratamento de falhas

- O boot não depende de cartão, rádio ou emissor IR.
- A remoção do cartão é detectada pela leitura do primeiro setor, a cada dois segundos com o explorador aberto. A falha libera os recursos e oferece nova tentativa.
- Escritas do explorador comparam o primeiro setor com o lido na montagem, para não gravar em um cartão trocado.
- Cópias incompletas são removidas. O perfil é gravado em arquivo temporário e conferido antes da troca.
- Ações destrutivas passam por uma confirmação que começa em **Cancelar**.
- O envio IR tem prazo de 150 ms e o microfone, de 1.500 ms sem dados.

## Limitações conhecidas

- As telas são encadeadas à mão em `Aplicacao.cpp`, sem registro.
- Gravador e Diagnóstico acessam microfone e alto-falante a partir da `ui`.
- Não há CI. Testes e verificação de camadas são executados localmente.
- `Energia::indicarTransmissaoIR` prevê o LED azul, mas nenhuma tela o aciona.
- Não há OTA, embora a tabela de partições reserve uma segunda área de aplicação.
