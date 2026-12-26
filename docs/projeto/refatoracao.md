# Plano de refatoração da arquitetura

Este plano registra as mudanças previstas. O estado atual está na [arquitetura](../arquitetura/README.md).

Situação: etapas 1 e 2 concluídas. Da etapa 6, existem o verificador de camadas e a documentação. Faltam as etapas 3, 4 e 5 e a execução automática no GitHub Actions, adiada por enquanto. O comportamento do aparelho, a chave da NVS e o formato de `chorinho.json` não mudam.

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

Uma tabela constante de funções, sem herança nem memória dinâmica:

```cpp
struct Tela {
    void (*abrir)();
    bool (*tratar)(Acao);   // true pede o redesenho
    bool (*atualizar)();    // true pede o redesenho
    void (*desenhar)();
    void (*interromper)();  // bloqueio ou aviso
};
```

O registro em `app` liga cada item do menu a um identificador, e não a uma posição. Uma tela nova passa a exigir a pasta dela e uma linha no registro. A interface exata será fechada na etapa 4, porque Explorador e Teclado leem a entrada de forma própria.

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

## Pronto quando

- Nenhum arquivo inclui uma camada acima da sua.
- `src/ui` não usa `Speaker`, `Mic` nem `Keyboard` diretamente.
- Os testes existentes passam sem perder casos.
- O heap livre mínimo não piora mais de 2 KB e o binário não cresce mais de 2% em relação à etapa 0.
- Roteiro manual aprovado no aparelho: SD, áudio, gravação, teclados, avisos sobre o bloqueio e perfil JSON.

## Fora do escopo

Funções novas, mudanças visuais, injeção de dependências por contêiner e hierarquias de classes.
