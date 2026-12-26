# Arquitetura

O Chorinho é um monólito modular em C++ sobre Arduino-ESP32. Um loop cooperativo cuida da interface e da maior parte dos serviços. Tarefas do FreeRTOS entram apenas nas operações demoradas do cartão.

- [Ciclo principal](ciclo-principal.md): inicialização, eventos globais, entrada e contrato das telas.
- [Concorrência](concorrencia.md): tarefas, sincronização, posse do cartão e recursos compartilhados.
- [Persistência](persistencia.md): NVS, perfil, formato JSON e gravação segura no cartão.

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

Cada camada usa apenas as que estão abaixo dela, e pode pular níveis.

| Camada | Local | Conteúdo |
|---|---|---|
| `app` | `src/app` | `Aplicacao` lê o teclado, encaminha ações e escolhe a tela. `EventosGlobais` trata bloqueio, avisos, inatividade, energia e cabeçalho |
| `ui` | `src/ui` | Uma pasta por tela em `telas`, peças reutilizáveis em `componentes`, medidas em `Layout.h` e cores em `Tema.h` |
| `services` | `src/services` | `armazenamento`, `audio`, `conectividade` e `sistema` |
| `config` | `include/config`, `src/config` | Perfil e seus limites, formato JSON, gravação na NVS e identificação do firmware |
| `core` | `include/core` | Máquinas de estado, validações, formatos e cálculos, sem acesso ao hardware |

`include/third_party` guarda o `dr_mp3`, fora das camadas.

[verificar_camadas.py](../../scripts/verificar_camadas.py) lê as diretivas `#include` de `include` e `src`, resolve cada arquivo do projeto e falha quando o destino pertence a uma camada acima da origem. Também acusa caminhos de camada que não existem. Cabeçalhos de bibliotecas são ignorados.

## Decisão e efeito

O padrão mais comum separa **decisão** e **efeito**. O `core` recebe o estado e uma ação e devolve um comando. A tela ou o serviço executa o comando.

O explorador mostra o padrão completo:

1. `navegarLista`, no `core`, recebe o modo, a ação e a pasta atual e devolve, por exemplo, `Comando::MudarPagina`.
2. `Explorador.cpp`, na `ui`, inicia a leitura da página em segundo plano.
3. `Cartao.cpp`, em `services`, percorre o diretório.

A mesma divisão vale para o painel do relógio, o formulário IR, a sessão HID e a detecção de carga. Por isso, essas regras são testadas no computador. Quando a regra precisa acionar o hardware, ela recebe a operação como parâmetro. `Conectividade::alternar` recebe o driver, e `TecladoHid::Sessao` recebe a função de envio.

## Tratamento de falhas

- O boot não depende de cartão, rádio ou emissor IR.
- A remoção do cartão é detectada pela leitura do primeiro setor, a cada dois segundos com o explorador aberto. A falha para o áudio, libera os recursos e oferece nova tentativa.
- Criar, renomear, colar, excluir e formatar comparam o primeiro setor com o lido na montagem, para não gravar em um cartão trocado.
- Cópias incompletas são removidas. O perfil é gravado em arquivo temporário e conferido antes da troca.
- Ações destrutivas passam por uma confirmação que começa em **Cancelar**.
- O envio IR tem prazo de 150 ms e o microfone, de 1.500 ms sem dados.

## Limitações conhecidas

- As telas são encadeadas à mão em `Aplicacao.cpp`, sem registro.
- Gravador e Diagnóstico acessam microfone e alto-falante a partir da `ui`.
- Gravador e reprodutor usam o cartão dentro do loop. Um cartão lento pode atrasar a interface.
- `Energia::indicarTransmissaoIR` prevê o LED azul, mas nenhuma tela o aciona.
- Não há CI. Testes e verificação de camadas são executados localmente.
- Não há OTA, embora a tabela de partições reserve uma segunda área de aplicação.

O [plano de refatoração](../projeto/refatoracao.md) trata das duas primeiras.
