# Apps de exemplo

Cada pasta é um app em Lua para copiar para `/apps` no cartão SD. **O firmware ainda não abre apps do cartão.** Isso depende dos estágios A0 a A4 do [plano](../../PLANO.md).

| App | Descrição | Situação |
|---|---|---|
| [ventura](ventura/principal.lua) | Rola de um a seis dados, de D4 a D20 | Completo em código, testado só no computador |

Os testes do Ventura ficam em `tests/native/test_ventura` e usam uma API simulada.
