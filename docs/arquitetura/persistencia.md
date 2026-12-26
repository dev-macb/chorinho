# Persistência

| Dado | Local | Observações |
|---|---|---|
| Perfil | NVS, espaço `chorinho`, chave `perfil` | JSON de até 2.048 bytes, o mesmo formato do cartão |
| Alarmes e foco do Pomodoro | NVS, espaço `chorinho`, chave `relogio_v1` | Bloco binário de 16 bytes. Migra o formato antigo de 20 bytes |
| Ajustes antigos | NVS, chaves `brilho`, `volume`, `inatividade`, `wifi` e `ble` | Lidos somente enquanto `perfil` não existir |
| Cópia do perfil | `/chorinho.json` no SD | Exportação e importação manuais |
| Áudio, scripts e arquivos | SD | `/audio` e `/scripts` |
| Vínculos Bluetooth | NVS, mantida pelo NimBLE | Fora do espaço `chorinho` |

**Restaurar padrões** limpa todo o espaço `chorinho`, inclusive os alarmes. Hora do sistema, contagens, sonecas e sessões ficam na RAM. O SPIFFS é apenas consultado.

## Mudança do perfil

`Config::alterar` é o caminho para mudar o perfil. Ele copia o atual, aplica a mudança, valida, grava na NVS e só então troca o perfil em uso. Uma falha de gravação preserva o valor anterior:

```cpp
Config::alterar([=](Config::Perfil& p) { p.brilho = 60; });
```

`Ajuste` guarda o valor salvo e o valor em edição de brilho e volume. Isso permite a prévia imediata e o cancelamento sem tocar na NVS.

## Formato do perfil

[Perfil.h](../../include/config/Perfil.h) define os campos, os padrões e a função `valido`. [PerfilJson.h](../../include/config/PerfilJson.h) lê e escreve o formato, usado tanto na NVS quanto no cartão. O [perfil de fábrica](../chorinho.json) serve de exemplo.

A raiz contém `versao`, sempre 1, `padroes` e, opcionalmente, `extras`.

| Campo | Tipo e valores | Padrão |
|---|---|---|
| `padroes.brilho` | Inteiro de 5 a 100, múltiplo de 5 | 80 |
| `padroes.volume` | Inteiro de 0 a 100, múltiplo de 5 | 30 |
| `padroes.inatividade` | 0, 15, 30, 60, 120, 300 ou 600 segundos | 0, nunca apaga |
| `padroes.wifi`, `padroes.ble` | Booleano | `false` |
| `padroes.iniciarBloqueado` | Booleano, opcional | `false` |
| `extras.leituraMs` | Tempo mínimo da montagem do SD, de 0 a 5.000 ms | 1000 |
| `extras.tomHz` | Frequência da prévia sonora, de 100 a 2.000 Hz | 660 |
| `extras.passoMs` | Tempo por pixel dos textos deslizantes, de 10 a 200 ms | 35 |

A leitura é estrita. Ela recusa:

- versão diferente de 1, campos ausentes ou tipos errados;
- campos desconhecidos fora de `extras`;
- mais de cinco níveis de profundidade;
- conteúdo após o JSON ou bytes nulos;
- textos acima de 2.048 bytes.

Os extras omitidos usam os valores de fábrica. Outras chaves dentro de `extras` são preservadas sem execução. O perfil normalizado também precisa caber em 2.048 bytes.

Para acrescentar um campo, altere `Perfil`, `valido`, `ler` e `escrever`. Torne-o opcional na leitura para aceitar perfis anteriores, atualize o perfil de fábrica e acrescente casos aos testes.

## Exportação e importação

[PerfilSD.cpp](../../src/services/armazenamento/PerfilSD.cpp) executa as duas operações na tarefa `perfilSD`. A exportação troca o arquivo sem deixar o cartão sem uma cópia válida:

1. Recusa se `chorinho.tmp` ou `chorinho.bak` existirem, pois indicam uma gravação interrompida.
2. Cria `/audio` e `/scripts`, se necessário.
3. Grava `chorinho.tmp`, relê e compara o conteúdo.
4. Renomeia o arquivo atual para `.bak` e o temporário para `.json`.
5. Remove o `.bak`. Se a segunda troca falhar, o `.bak` volta ao nome original.

| Interrupção | Estado do cartão |
|---|---|
| Durante a gravação do temporário | `.json` intacto e `.tmp` parcial |
| Entre as duas trocas | `.bak` com a versão anterior e `.tmp` com a nova |
| Antes de remover o `.bak` | `.json` novo e `.bak` anterior |

Nos três casos, a próxima exportação pede a recuperação manual.

A importação lê o arquivo, valida e grava na NVS. A interface reinicia o aparelho em seguida. Um perfil inválido não altera a NVS.
