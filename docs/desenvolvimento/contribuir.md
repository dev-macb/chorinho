# Como contribuir com código

## Passo a passo

1. Escreva as regras em `include/core/<assunto>` e teste-as em `test`.
2. Coloque o acesso ao hardware em `src/services/<assunto>`. Falhas devem ter retorno e não podem impedir o boot.
3. Crie a tela em `src/ui/telas/<nome>`, conforme o [guia de telas](../interface/telas.md).
4. Ligue a tela em `src/app/Aplicacao.cpp`: abertura, `tratar`, `desenhar` e atualização em segundo plano.
5. Defina em `EventosGlobais.cpp` o que acontece no bloqueio.
6. Se usar o cartão, um canal de áudio ou um canal RMT, confira os [recursos compartilhados](../arquitetura/concorrencia.md#recursos-compartilhados).
7. Execute os testes, a compilação e a verificação de camadas.
8. Atualize a página do recurso em `docs/manual` e em `docs/modulos` e a situação nos [requisitos](../projeto/requisitos.md).

## Onde colocar cada parte

| Se o código | Pertence a |
|---|---|
| Decide, valida, calcula ou formata sem hardware | `include/core` |
| Lê ou grava preferências | `src/config` |
| Acessa periférico, arquivo ou cria tarefa | `src/services` |
| Desenha ou interpreta a entrada de uma tela | `src/ui` |
| Coordena telas e eventos do aparelho | `src/app` |

## Convenções

- Use português em nomes próprios do projeto, comentários e mensagens. Preserve os identificadores exigidos pelas bibliotecas e ferramentas.
- Agrupe funções em namespaces. Evite herança e memória dinâmica quando uma função ou estrutura simples resolver.
- Guarde o tempo em `uint32_t` e compare por subtração, para suportar o estouro de `millis()`.
- Não espere em laço na interface. Operações longas do cartão usam `Cartao::executarEmSegundoPlano`.
- Comente o motivo de uma decisão, não o que a linha faz.
- Não registre segredos, códigos de pareamento ou texto digitado na serial.
