# Hardware

O firmware tem um único alvo: o **M5Stack Cardputer v1.1**. O esquema completo está na [página do fabricante](https://docs.m5stack.com/en/core/Cardputer_v1.1). Partições e bibliotecas estão em [plataforma](plataforma.md).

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
| LED RGB | Alimentação, envio infravermelho e simulação |
| Bateria | Tensão pelo ADC. A placa não informa o estado de carga ao driver |
| Rádio | Wi-Fi de 2,4 GHz em modo estação e BLE. Não há Bluetooth clássico |

## Pinos definidos no projeto

O M5Unified e o M5Cardputer configuram os demais.

| Função | GPIO | Definição |
|---|---|---|
| SD: SCK, MISO, MOSI e CS | 40, 39, 14 e 12 | `Cartao.cpp` |
| LED RGB | 21 | `Energia.cpp` |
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

O descritor é registrado por objetos globais antes do início do USB. Por isso, uma interface nova também precisa existir desde a inicialização. A porta COM pode mudar em relação ao modo de download.
