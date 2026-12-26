# Lua 5.4.8

Cópia de `lua-5.4.8.tar.gz`, de [lua.org](https://www.lua.org/ftp/). SHA-256 conferido:

```text
4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae
```

## Mudanças locais

Somente em `src/luaconf.h`:

| Opção | Original | Aqui | Motivo |
|---|---|---|---|
| `LUA_32BITS` | 0 | 1 | Inteiros e decimais de 32 bits |
| `LUAI_MAXSTACK` | 1.000.000 | 3.000 | Limita a recursão de funções Lua |
| `LUAI_MAXCCALLS` | 200 | 60 | Protege a pilha do `loop()` |
| `MAXCCALLS` | 200 | 60 | O mesmo, na busca de padrões |

Arquivos retirados: `lua.c`, `luac.c`, `linit.c`, `liolib.c`, `loslib.c`, `ldblib.c`, `loadlib.c` e `lcorolib.c`. Assim, o acesso a arquivos, ao sistema, à depuração e às corrotinas não existe no firmware.
