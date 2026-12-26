# Apps de exemplo

Cada pasta é um app em Lua para copiar para `/apps` no cartão SD. Abra o app pelo menu **Apps → Instalados** no firmware padrão.

| App | Descrição | Situação |
|---|---|---|
| [ola](ola/principal.lua) | Contador simples, que guarda o valor ao sair | Exemplo mínimo da API 1 |
| [ventura](ventura/principal.lua) | Rola de um a seis dados, de D4 a D20, ou lança moedas | Exemplo 0.2.0 testado no computador, com validação na placa pendente |

Os testes do Ventura ficam em `tests/native/test_ventura`. Eles cobrem as regras com uma API simulada e exercitam as rolagens com as funções Lua do firmware e periféricos simulados.
