# Plataforma

A compilação é definida em [platformio.ini](../../platformio.ini).

## Ambientes

| Ambiente | Uso |
|---|---|
| `cardputer` | Firmware da placa |
| `cardputer_metricas` | O mesmo firmware com `CHORINHO_MEDIR_UI` |
| `cardputer_lua` | Ensaio A0 com `CHORINHO_TESTE_LUA`. **Apps → Instalados** abre o ensaio dedicado |
| `native` | Testes no computador, sem código de hardware |

## Opções de compilação

| Opção | Motivo |
|---|---|
| `ARDUINO_USB_MODE=0` | Usa o TinyUSB, necessário para HID e MSC |
| `ARDUINO_USB_CDC_ON_BOOT=1` | Direciona a serial para o USB |
| `-Wl,--wrap=tud_msc_scsi_cb` | Atende a sincronização de cache das [transferências USB](../modulos/transferencias-usb.md#sincronização-de-cache) |
| `CONFIG_BT_NIMBLE_MAX_CONNECTIONS=1` | Limita a uma conexão e reduz memória |
| `CONFIG_BT_NIMBLE_ROLE_CENTRAL=0` | Remove o papel central, não utilizado |

## Partições da flash

O projeto usa a tabela `default_8MB.csv` do Arduino-ESP32.

| Partição | Início | Tamanho | Uso |
|---|---|---|---|
| `nvs` | 0x9000 | 20 KiB | Preferências, alarmes e vínculos BLE |
| `otadata` | 0xE000 | 8 KiB | Seleção da aplicação |
| `app0` | 0x10000 | 3.264 KiB | Firmware |
| `app1` | 0x340000 | 3.264 KiB | Reservada, sem OTA implementado |
| `spiffs` | 0x670000 | 1.536 KiB | Consultada em **Arquivo → Interno** |
| `coredump` | 0x7F0000 | 64 KiB | Registro de falhas do ESP-IDF |

`.pio/build/cardputer/firmware.bin` contém somente a aplicação. Não o grave no endereço 0x0.

## Dependências

As versões são fixas. Ao atualizar uma delas, repita a [validação na placa](../desenvolvimento/testes.md#validação-na-placa).

| Dependência | Versão | Uso |
|---|---|---|
| Plataforma `espressif32` | 6.7.0 | Arduino-ESP32 2.0.16 |
| M5Cardputer | 1.1.1 | Teclado e placa |
| M5Unified | 0.3.1 | Energia, áudio e botões |
| M5GFX | 0.3.1 | Tela, fontes e imagens |
| NimBLE-Arduino | 2.6.0 | Teclado e busca BLE |
| ArduinoJson | 7.4.2 | Perfil |
| [Lua](../../lib/lua/LEIAME.md) | 5.4.8, incluída em `lib/lua` | Apps do cartão SD, com `LUA_32BITS` e limites locais de pilha e recursão |
| IRremote | 5.0.0 | Declarada no projeto. O envio NEC usa o driver RMT, não essa biblioteca |
| dr_mp3 | Incluída em `include/third_party` | Decodificação de MP3 |
| Unity | 2.6.1 | Testes nativos |
