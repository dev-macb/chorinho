# Viabilidade da Lua

Roteiro e resultados do estágio A0 do [plano](../../PLANO.md#a0--viabilidade). O teste existe somente no ambiente `cardputer_lua`, na branch `experimento/lua-viabilidade`. O firmware normal não muda.

## Como medir

1. Compile a referência e o teste. Anote a linha `Flash:` de cada um:

   ```powershell
   .\.venv\Scripts\pio.exe run -e cardputer
   ```

   ```powershell
   .\.venv\Scripts\pio.exe run -e cardputer_lua
   ```

2. Rode as suítes nativas, que agora incluem `test_apps`:

   ```powershell
   .\chorinho.cmd testar
   ```

3. Com o [backup da flash](../desenvolvimento/recuperacao.md) feito e a porta confirmada, grave o teste:

   ```powershell
   $porta = Read-Host "Porta do Cardputer"
   .\.venv\Scripts\pio.exe run -e cardputer_lua -t upload --upload-port $porta
   ```

4. Abra o monitor serial, se quiser copiar as linhas `LUA,...`. A tela final traz as medidas principais:

   ```powershell
   .\.venv\Scripts\pio.exe device monitor -b 115200
   ```

5. Reinicie com o Bluetooth **desligado** e abra **Apps → Instalados**. O teste roda sozinho por cerca de 30 segundos: animação, erros forçados e 50 aberturas. Nos dois laços infinitos, a tela congela por 2 segundos, como esperado. Não bloqueie nem saia durante a medição.
6. Ligue o Bluetooth em **Configurações → Conectividade**, reinicie e repita.
7. Para voltar ao firmware normal, grave o ambiente `cardputer`.

Se o aparelho reiniciar durante o teste, anote qual erro forçado estava na tela.

## Resultados no computador

Compilação de 32 bits com GCC 6.3, os mesmos limites e uma API de desenho simulada. Não comprovam o comportamento na placa.

| Medida | Resultado |
|---|---|
| Lua com as bibliotecas, sem app | Cerca de 8 KiB |
| Seis dados animados, 3.000 quadros | Pico de 17.250 bytes, para um limite de 65.536 |
| Nove erros forçados | Todos devolvem o controle |
| Falta de memória em pontos variados da abertura | Sem queda e sem vazamento |

**Lacuna encontrada:** o limite de tempo só age entre instruções da Lua. `table.move` com 300 milhões de posições rodou por 6,8 s, e `string.rep` de um texto vazio e uma busca de padrão custosa também passaram do limite. O estágio A3 precisa limitar os argumentos das duas primeiras. A busca de padrão continua como risco conhecido.

## Resultados na placa

A preencher.

| Medida | Meta | Bluetooth desligado | Bluetooth ligado |
|---|---|---|---|
| Firmware de referência | — | | — |
| Firmware com a Lua | Até 2.673.868 bytes | | — |
| Quadros por segundo | 25 | | |
| Heap livre com o app aberto | 60 KiB | | |
| Maior bloco livre com o app aberto | — | | |
| Memória da Lua | Até 64 KiB | | |
| Pilha livre, de 16.384 bytes | 2.048 bytes | | |
| Erros contidos | 9 de 9 | | |
| Variação do heap em 50 ciclos | Queda de até 1 KiB | | |

A pilha do `loop()` foi ampliada de 8 para 16 KiB só no teste. O uso medido define o tamanho final: total menos o valor livre, mais 2 KiB de folga. Essa ampliação consome 8 KiB do heap, já incluídos na medida.
