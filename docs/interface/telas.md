# Telas

## Como acrescentar uma tela

1. Coloque as regras que podem ser testadas no computador na pasta do assunto em `include/core`. Mantenha o acesso ao hardware em `src/services`. Para alterar o perfil, use `Config::alterar`.
2. Em uma pasta própria de `src/ui/telas`, receba os dados necessários para desenhar. O carrossel, por exemplo, recebe `const Estado&` e deixa a navegação com o controlador em `Aplicacao.cpp`.
3. Desenhe com os [componentes](README.md#componentes) e as cores de `Tema.h`. Cadastre o símbolo em `Icones.h` na ordem do enum.
4. Exponha as funções do [contrato das telas](../arquitetura/ciclo-principal.md#contrato-das-telas) e cadastre a tela em `Telas.cpp`.
5. Use os callbacks do registro para tratar bloqueio, aviso, tela apagada e retomada, conforme o comportamento da tela.

## Encaminhamento

Em `Aplicacao.cpp`, encaminhe a entrada à ferramenta aberta antes de consultar a seleção do submenu. O explorador tem prioridade sobre as configurações enquanto a tela de formatação está aberta. Ao sair, o menu de armazenamento mantém a seleção.

`Configuracoes.cpp` guarda os valores em edição e acompanha o resultado da importação e da exportação. Durante essas operações, a entrada fica bloqueada.

Os destinos `Instalados` e `Gerenciar` usam telas próprias. Durante a execução Lua, **Instalados** encaminha o teclado diretamente ao app. O firmware reserva Esc e G0 e retoma a navegação do menu ao sair. Consulte o [módulo Apps](../modulos/apps.md) para o fluxo entre interface, VM e microSD.

## Redesenho completo

Os manipuladores de ação retornam `true` para solicitar que o menu recomponha o conteúdo. Depois de uma atualização parcial, retornam `false` para evitar outra limpeza.

- Ao trocar de tela, `desenharConteudo` para a rolagem e limpa a área abaixo do separador.
- `cabecalho` já limpa o topo.
- Para voltar à barra de status, use `EventosGlobais::restaurarStatus()`, que recompõe todos os campos.
- Ao retornar do bloqueio, mantenha o desenho integral.

## Telas que usam o cartão

Inicie o trabalho com `Cartao::executarEmSegundoPlano` e guarde o resultado do próprio fluxo. Enquanto a tarefa roda, desenhe apenas o indicador e aceite somente o cancelamento permitido para a operação. Leia os dados depois da [publicação do resultado](../arquitetura/concorrencia.md#tarefas-do-cartão).
