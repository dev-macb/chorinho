# Módulos

Como cada funcionalidade está implementada, com seus limites e pontos de extensão. As regras ficam em `include/core`, os serviços em `src/services` e as telas em `src/ui/telas`.

| Módulo | Regras | Serviço | Tela |
|---|---|---|---|
| [Apps](apps.md) | `apps` | `apps/AppsSD`, `MotorLua`, `ApiLua`, `SalvosLua` | `apps/Instalados`, `Gerenciar` |
| [Bloqueio](bloqueio.md) | `bloqueio` | Nenhum | `bloqueio` |
| [Relógio](relogio.md) | `relogio` | `sistema/Tempo`, `sistema/Relogio.h` | `relogio` |
| [Energia](energia.md) | `energia` | `sistema/Energia` | `configuracoes` |
| [Cartão SD](cartao-sd.md) | `armazenamento` | `armazenamento/Cartao`, `TarefaSD` | `explorador` |
| [Explorador](explorador.md) | `armazenamento`, `teclado/Simulacao.h` | `armazenamento/Cartao` | `explorador` |
| [Transferências USB](transferencias-usb.md) | Nenhuma | `armazenamento/DiscoUsb` | `transferencias` |
| [Áudio](audio.md) | `audio` | `audio`, `armazenamento/Cartao` | `explorador`, `gravador` |
| [Rádios e buscas](radios.md) | `conectividade/Radio.h`, `RedeWifi.h`, `FluxoWifi.h` | `conectividade/Conectividade`, `BuscaBle`, `BuscaWifi`, `ConexaoWifi`, `RedeSalva` | `configuracoes`, `bluetooth`, `wifi` |
| [Teclado HID](teclado-hid.md) | `teclado/Teclado.h` | `conectividade/TecladoUsb`, `TecladoBle` | `teclado` |
| [Infravermelho](infravermelho.md) | `conectividade/Infravermelho.h` | `conectividade/Infravermelho` | `infravermelho` |
| [Diagnóstico](diagnostico.md) | `sistema/Diagnostico.h` | `sistema/Diagnostico` | `diagnostico` |

O perfil e as configurações gravadas estão em [persistência](../arquitetura/persistencia.md).
