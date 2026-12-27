# Rádios e buscas

## Wi-Fi e Bluetooth

[Conectividade.cpp](../../src/services/conectividade/Conectividade.cpp) liga e desliga o Wi-Fi em modo estação e o controlador BLE. Ligar um rádio não inicia busca, anúncio nem conexão. Não há credenciais de Wi-Fi no firmware, e `WiFi.persistent(false)` impede que o SDK grave configurações próprias.

`alternar` aplica a mudança, grava a preferência e desfaz a mudança se a gravação falhar:

| Resultado | Situação |
|---|---|
| `Ok` | Rádio alterado e preferência gravada |
| `FalhaRadio` | O driver recusou a mudança. Nada foi gravado |
| `FalhaGravacao` | A NVS falhou e o rádio voltou ao estado anterior |
| `FalhaReversao` | A NVS falhou e o rádio não voltou |

O Arduino-ESP32 libera a memória do BLE antes de `setup()` quando ninguém declara uso. O firmware define `btInUse()` para impedir isso e permitir ligar o Bluetooth depois.

## Uso exclusivo do BLE

O NimBLE inicializa o próprio controlador. Por isso, a busca e o teclado Bluetooth seguem o mesmo roteiro:

1. Guardam se o Bluetooth estava ligado e o desligam.
2. Inicializam o NimBLE e executam o trabalho.
3. Encerram o NimBLE e religam o controlador, se necessário.

A preferência salva não muda. Um recurso novo de BLE deve seguir a mesma ordem.

## Busca BLE

[BuscaBle.cpp](../../src/services/conectividade/BuscaBle.cpp) faz uma busca passiva de cinco segundos, com até 32 resultados. Em modo passivo, o aparelho só escuta os anúncios, sem enviar pedidos de dados adicionais nem conectar. Alguns dispositivos só informam o nome em resposta a esses pedidos e aparecem apenas com o endereço.

O callback de término publica o motivo em um atômico. O loop copia os resultados, troca caracteres de controle nos nomes por espaço e ordena por sinal e, no empate, por endereço.

## Busca Wi-Fi

[BuscaWifi.cpp](../../src/services/conectividade/BuscaWifi.cpp) faz uma busca ativa e assíncrona com a biblioteca `WiFi`. As regras da lista ficam em [RedeWifi.h](../../include/core/conectividade/RedeWifi.h): descartar redes ocultas, unir pontos da mesma rede, ordenar por sinal e limitar a 32.

Se o Wi-Fi estava desligado, o serviço o liga para a busca e o desliga ao terminar, cancelar ou falhar. A preferência salva não muda.

Ao cancelar, o serviço interrompe a busca e espera até 100 ms pelo evento de término. Desligar o rádio antes desse evento deixaria a biblioteca no estado de busca até vencer o prazo dela.
