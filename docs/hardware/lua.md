# Lua 5.4.8 no Chorinho

Antes de compilar ou rodar os testes nativos, o PlatformIO prepara a biblioteca local em `lib/lua`. Em um clone novo, o script baixa o pacote oficial [lua-5.4.8.tar.gz](https://www.lua.org/ftp/lua-5.4.8.tar.gz), verifica seu SHA-256 e aplica os ajustes abaixo. A cópia local é reaproveitada sem acesso à rede se os arquivos e a configuração conferirem. Se forem incompatíveis, mova a pasta para outro local e rode o build novamente para gerar uma cópia compatível.

O pacote oficial tem SHA-256 `4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae`. O [script de preparação](../../tools/preparar_lua.py) também confere os fontes finais, incluindo os ajustes em `luaconf.h`. A biblioteca inclui a [licença MIT](../../tools/lua.LICENSE).

| Opção | Valor no Chorinho | Motivo |
|---|---|---|
| `LUA_32BITS` | `1` | Inteiros e decimais de 32 bits |
| `LUAI_MAXSTACK` | `3000` | Limite da pilha de valores Lua |
| `LUAI_MAXCCALLS` | `60` | Limite de chamadas aninhadas para proteger a pilha do firmware |
| `MAXCCALLS` | `60` | Limite de recursão na busca de padrões |

A preparação exclui `lua.c`, `luac.c`, `linit.c`, `liolib.c`, `loslib.c`, `ldblib.c`, `loadlib.c` e `lcorolib.c`. Os [apps de exemplo](../../exemplos/apps) continuam versionados.
