# Plano de refatoração da arquitetura

Este plano registra as mudanças previstas. O estado atual está na [arquitetura](../arquitetura/README.md).

As etapas 1 a 5 foram implementadas. A etapa 6 foi concluída com a primeira execução do GitHub Actions e a gravação verificada do artefato no Cardputer. Os testes manuais de bancada e parte da medição da linha de base continuam pendentes.

## Problemas encontrados

Os problemas 1, 2 e 8 foram resolvidos nas etapas 1 e 2. Os nomes de arquivos são os da época do levantamento.

| # | Problema | Onde |
| --- | --- | --- |
| 1 | `config` e `services` dependem um do outro | `config/Arquivo.cpp` usa `Cartao` e `TarefaSD`; `Ajustes`, `Conectividade` e `Energia` usam `config` |
| 2 | Dois serviços copiam o perfil inteiro, mudam um trecho e salvam | `Ajustes::salvarTela` e `Conectividade::Driver::salvar` |
| 3 | O menu conhece todas as telas, em cadeias de `if` repetidas para tratar e desenhar | `Menu.cpp`, `EventosGlobais.cpp` |
| 4 | Os destinos do menu são identificados por posição (`categoria() == 2 && linha() == 3`) | `core/MenuPrincipal.h` |
| 5 | Telas acessam hardware além do display | `Gravador.cpp` controla microfone, alto-falante e arquivo; `Diagnostico.cpp` consulta o áudio; o teclado é lido em vários arquivos |
| 6 | Os canais de áudio 0 a 3 são reservados em arquivos separados, sem um lugar comum | `Ajustes`, `Diagnostico`, `Tempo`, `Reprodutor` |
| 7 | Vários fluxos montam e desmontam o mesmo cartão, sem um dono | Explorador, Gravador, Diagnóstico e perfil JSON |
| 8 | `include/core` reúne mais de 30 arquivos sem divisão por assunto, e algumas regras de domínio dependem do menu | `PainelRelogio.h`, `Sistema.h`, `ControleSD.h`, `Diagnostico.h` |

## Arquitetura proposta

Cada camada só conhece as que estão abaixo dela:

```text
app        ciclo principal, eventos globais e registro das telas
  ui       telas, componentes, tema e layout
    services   hardware e tarefas em segundo plano
      config     perfil, validação e gravação na NVS
        core       regras puras, testáveis sem placa
```

```text
include/core/
├── armazenamento/  audio/  bloqueio/  conectividade/
├── energia/  relogio/  teclado/  sistema/
└── interface/      ações, navegação, rolagem e desenho
include/config/     Perfil e PerfilJson
src/
├── app/            Aplicacao (antes Menu.cpp), EventosGlobais, Telas (registro)
├── config/         Preferencias
├── services/
│   ├── armazenamento/  Cartao, TarefaSD, TransferenciaSD, DiscoUsb, Interno, PerfilSD
│   ├── audio/          Som, Microfone, Reprodutor, Mp3
│   ├── conectividade/  Conectividade, TecladoBle, TecladoUsb, BuscaBle, Infravermelho
│   └── sistema/        Energia, Relogio, Tempo, Ajustes, Entrada, Diagnostico
└── ui/
    ├── componentes/
    └── telas/      abertura, bloqueio, menu, configuracoes, explorador,
                    relogio, gravador, diagnostico, teclado, bluetooth,
                    infravermelho, transferencias
```

### Contrato das telas

O [contrato em app](../../src/app/Telas.h) e o [registro](../../src/app/Telas.cpp) usam uma tabela constante de funções. A abertura consulta o identificador `Menu::Destino` associado ao item. O contrato prevê ações de menu, entrada própria, atualizações em segundo plano e interrupções por bloqueio ou aviso.

### Configuração

- `Config::alterar` recebe uma função que muda só os campos necessários, valida, grava e devolve o resultado.
- `Arquivo` vira `services/armazenamento/PerfilSD`. Isso desfaz o ciclo entre `config` e `services`.
- O rascunho da tela de ajustes fica na tela. O serviço recebe apenas o valor a aplicar.

## Etapas

Cada etapa é um PR pequeno, compila sozinha e pode ser revertida.

| Etapa | Entrega | Risco |
| --- | --- | --- |
| 0. Base segura | PR atual conferido no Cardputer e integrado; tamanho do binário e heap anotados | Baixo |
| 1. Configuração | `PerfilSD` em `services`, `Config::alterar` e testes de gravação | Baixo |
| 2. Core por assunto | Arquivos movidos para subpastas, sem mudar lógica | Baixo, com muitos arquivos |
| 3. Serviços | `Som` com os canais em um só lugar, `Microfone`, `Entrada` e um dono para a montagem do cartão | Alto: áudio, SD e tarefas |
| 4. Telas | Contrato, registro e identificadores no menu, uma tela por commit | Médio |
| 5. Telas grandes | Dividir Explorador e Configurações | Médio |
| 6. Garantia | Script que recusa dependência entre camadas no sentido errado, rodando no Actions; documentação atualizada | Baixo |

## Resultado da etapa 6

- **GitHub Actions.** A primeira execução do [workflow Firmware](../../.github/workflows/firmware.yml), disparada pelo push do commit `1acce30` na branch `dev`, concluiu com sucesso. Passaram a compilação do ambiente `cardputer`, os testes Python e nativos e a verificação de dependências entre camadas. [Execução 51985112599](https://github.com/dev-macb/chorinho/actions/runs/51985112599)
- **Artefato.** O ZIP publicado teve o SHA-256 conferido após o download e contém o `firmware.bin` de **2.076.592 bytes**. [Artefato 17926428563](https://github.com/dev-macb/chorinho/actions/runs/51985112599/artifacts/17926428563)
- **Gravação.** O binário do artefato foi gravado na partição `app0` do Cardputer v1.1, no endereço `0x10000`, pela `COM3`. O esptool verificou a integridade dos dados gravados.
- **Validação manual pendente.** A execução do roteiro de teclado, áudio, microSD e navegação foi adiada. O critério de aceite em bancada permanece aberto.

## Linha de base da etapa 0

Firmware do commit `f097218` em `dev`, compilado no Windows com PlatformIO, ambiente `cardputer` em modo release e plataforma `espressif32@6.7.0`.

| Verificação | Resultado |
| --- | --- |
| `chorinho.cmd compilar` | Concluída com sucesso |
| `chorinho.cmd testar` | 6 testes Python e 113 casos nativos passaram |
| `.pio/build/cardputer/firmware.bin` | 2.067.264 bytes, medidos no arquivo gerado |
| Flash reportada pelo PlatformIO | 2.066.901 de 3.342.336 bytes (61,8%) |
| RAM estática reportada pelo PlatformIO | 111.432 de 327.680 bytes (34,0%) |

No Cardputer v1.1, falta medir o menor heap livre amostrado (`min_heap_livre_B`) por tela e registrar o menor valor de toda a sessão. Use a variante `cardputer_metricas` do mesmo commit e o [roteiro de captura serial](../interface/desempenho.md#roteiro-de-comparação), passando por menu, lista do SD, reprodução, gravador, cronômetro e bloqueio. Registre os tempos de permanência por tela para repetir o cenário nas próximas versões. A validação funcional de bancada também está pendente.

Compare o tamanho do arquivo entre builds `cardputer` e o heap livre entre capturas `cardputer_metricas` executadas nas mesmas condições.

A captura parcial de 180 s na COM6 registrou 236.408 B livres na animação de abertura, o menor valor da sessão. No menu principal, o mínimo foi de 240.620 B e no bloqueio, de 240.836 B. O contador de descartes permaneceu em 54 em todas as amostras e o relatório não apontou janelas incompletas. Ainda faltam amostras da lista do SD, da reprodução, do gravador e do cronômetro.

## Pronto quando

### Ordem de implementação das pendências

| Ordem | Entrega | Depende de | Aceite |
| --- | --- | --- | --- |
| 1 | Registrar a linha de base de build, testes, tamanho do binário e heap no Cardputer | Firmware atual em `dev` | Identificar o commit e registrar o cenário de medição para repetir após cada mudança |
| 2 | Criar o serviço de entrada e migrar os consumidores do teclado físico | Linha de base | Navegação, digitação, diagnóstico, teclado USB/BLE e detecção de inatividade funcionam na placa |
| 3 | Centralizar canais e operações de saída em `Som` e mover a captura para `Microfone` | Linha de base | Reprodução, alarmes, prévia de volume e diagnóstico funcionam. Encerrar ou cancelar uma gravação libera o microfone e restaura a saída de áudio |
| 4 | Centralizar o ciclo de montagem do microSD no serviço de armazenamento | Linha de base e integração com o gravador | Explorador, gravação, perfil JSON e disco USB respeitam a posse do cartão. Falhas e cancelamentos liberam o acesso para a próxima operação |
| 5 | Introduzir identificadores estáveis, contrato e registro das telas em `app` | Serviços compartilhados | Migrar uma tela por commit e verificar abertura, eventos, redesenho e interrupção por bloqueio ou aviso |
| 6 | Dividir Explorador e Configurações por responsabilidade | Registro de telas | Preservar navegação, seleção, rascunhos, operações assíncronas e tratamento de erro |

As ordens 2 a 4 detalham a etapa 3. Separar saída de áudio e captura em PRs se a migração puder ser validada de forma independente. Em cada PR, executar `chorinho.cmd compilar`, `chorinho.cmd testar` e o verificador de camadas. Registrar os cenários de bancada executados e os que ainda dependem de acesso à placa. Antes de concluir a refatoração, repetir o roteiro completo e comparar heap e binário com a linha de base.

A [lista de requisitos](requisitos.md) mantém os requisitos de funcionalidades e seus critérios de aceite.

### Critérios finais

- Nenhum arquivo inclui uma camada acima da sua.
- `src/ui` não usa `Speaker`, `Mic` nem `Keyboard` diretamente.
- Os testes existentes passam sem perder casos.
- O heap livre mínimo não piora mais de 2 KB e o binário não cresce mais de 2% em relação à etapa 0.
- Roteiro manual aprovado no aparelho: SD, áudio, gravação, teclados, avisos sobre o bloqueio e perfil JSON.

## Fora do escopo

Funções novas, mudanças visuais, injeção de dependências por contêiner e hierarquias de classes.
