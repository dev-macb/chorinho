# Hardware e plataforma

O firmware tem um único alvo: o **M5Stack Cardputer v1.1**. A revisão está em [Firmware.h](../include/config/Firmware.h) e a compilação, em [platformio.ini](../platformio.ini). Para o esquema completo, consulte a [página do fabricante](https://docs.m5stack.com/en/core/Cardputer_v1.1).

## Recursos usados

| Recurso | Uso no Chorinho |
|---|---|
| ESP32-S3 | Sem uso de PSRAM |
| Flash de 8 MB | Aplicação, NVS e SPIFFS |
| Tela de 240 × 135 | Horizontal, rotação 0 do M5GFX |
| Teclado de 4 × 14 | 56 teclas. O diagnóstico conta 55, sem Esc |
| Botão G0 | Bloqueio, pelo `BtnA` |
| microSD | FAT/FAT32, por SPI |
| Alto-falante e microfone | Uso alternado, pelo M5Unified |
| Emissor IR | Somente transmissão. A placa não tem receptor |
| LED RGB | Alimentação e simulação |
| Bateria | Tensão pelo ADC. A placa não informa o estado de carga ao driver |
| Rádio | Wi-Fi em modo estação e BLE |

## Pinos definidos no projeto

O M5Unified e o M5Cardputer configuram os demais.

| Função | GPIO | Definição |
|---|---|---|
| SD: SCK, MISO, MOSI e CS | 40, 39, 14 e 12 | [Cartao.cpp](../src/services/armazenamento/Cartao.cpp) |
| LED RGB | 21 | [Energia.cpp](../src/services/sistema/Energia.cpp) |
| Iluminação e alimentação do LED | 38 | Citado em `Energia.cpp`, controlado pelo M5GFX |
| Emissor IR | 44 | `Firmware::pinoEmissorIR` |

O barramento do cartão opera a 25 MHz.

## Interfaces USB

O aparelho usa o TinyUSB (`ARDUINO_USB_MODE=0`) e apresenta três interfaces desde a inicialização:

| Interface | Função |
|---|---|
| CDC | Serial de registros e, na variante de diagnóstico, métricas |
| HID | Teclado físico, ativo só com a tela **Teclado USB** aberta |
| MSC | microSD, com mídia presente só durante **Transferências** |

O descritor é registrado por objetos globais antes do início do USB. A porta COM pode mudar em relação ao modo de download.

O Arduino-ESP32 2.x rejeita o comando SCSI de sincronização de cache. A opção `-Wl,--wrap=tud_msc_scsi_cb` permite que [DiscoUsb.cpp](../src/services/armazenamento/DiscoUsb.cpp) o atenda e repasse os demais ao callback original. Revise esse ponto ao atualizar a plataforma.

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

`.pio/build/cardputer/firmware.bin` contém somente a aplicação. Não o grave no endereço 0x0. Consulte [preservação e recuperação](recuperacao.md).

## Dependências

As versões são fixadas em `platformio.ini`.

| Dependência | Versão | Uso |
|---|---|---|
| Plataforma `espressif32` | 6.7.0 | Arduino-ESP32 2.0.16 |
| M5Cardputer | 1.1.1 | Teclado e placa |
| M5Unified | 0.3.1 | Energia, áudio e botões |
| M5GFX | 0.3.1 | Tela, fontes e imagens |
| NimBLE-Arduino | 2.6.0 | Teclado e busca BLE |
| ArduinoJson | 7.4.2 | Perfil |
| IRremote | 5.0.0 | Declarada no projeto. O envio NEC usa o driver RMT, não essa biblioteca |
| dr_mp3 | Incluída em `include/third_party` | Decodificação de MP3 |
| Unity | 2.6.1 | Testes nativos |

As opções do NimBLE limitam o firmware a uma conexão e desativam o papel central.
