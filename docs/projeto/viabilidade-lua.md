# Viabilidade da Lua

Roteiro e resultados do estágio A0 do [plano](../../PLANO.md#a0--viabilidade). O ensaio dedicado existe somente no ambiente `cardputer_lua`, na branch `experimento/lua-viabilidade`. A partir do A3, o firmware padrão também executa apps Lua pelo cartão SD.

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

Os 123 testes nativos e os 9 testes Python passaram. O PlatformIO mediu o uso da partição de 3.342.336 bytes nos dois builds:

| Ambiente | Flash usada | Partição ocupada |
|---|---:|---:|
| `cardputer` | 2.076.577 bytes | 62,1% |
| `cardputer_lua` | 2.187.437 bytes | 65,4% |

O build experimental acrescentou 110.860 bytes e ficou 486.431 bytes abaixo do teto do A0.

**Lacuna observada no A0:** `table.move`, `string.rep` e buscas de padrão custosas puderam ultrapassar o prazo durante chamadas internas em C. O A3 limitou os argumentos das duas primeiras. O [guia da API 1](../apps/README.md#limites-de-execução) registra esses limites e a restrição nas buscas de padrão.

## Resultados na placa

A preencher.

| Medida | Meta | Bluetooth desligado | Bluetooth ligado |
|---|---|---|---|
| Quadros por segundo | 25 | | |
| Heap livre com o app aberto | 60 KiB | | |
| Maior bloco livre com o app aberto | — | | |
| Memória da Lua | Até 64 KiB | | |
| Pilha livre, de 16.384 bytes | 2.048 bytes | | |
| Erros contidos | 9 de 9 | | |
| Variação do heap em 50 ciclos | Queda de até 1 KiB | | |

No A0, a pilha do `loop()` foi ampliada de 8 para 16 KiB no ambiente de teste. O A3 usa a mesma reserva no firmware padrão. O uso medido define o tamanho final: total menos o valor livre, mais 2 KiB de folga. Essa ampliação consome 8 KiB do heap, já incluídos na medida.
