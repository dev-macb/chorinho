# Chorinho

Firmware para o **M5Stack Cardputer v1.1**, com identidade visual própria e interface em português. Versão atual: `0.2.0-dev`.

O aparelho reúne ferramentas de uso diário, gerenciador do cartão SD, teclado USB e Bluetooth e uma tela de bloqueio com um cachorro animado, que mostra o que está ativo.

## Funcionalidades

| Área | Disponível |
|---|---|
| Bloqueio | Cenas animadas para SD, relógio, Bluetooth, Wi-Fi e bateria |
| Relógio | Três alarmes, cronômetro, temporizador e Pomodoro |
| Áudio | Reprodutor de MP3 e WAV, gravador WAV com espectro ao vivo |
| Arquivos | Navegar, criar pastas, renomear, copiar, mover, excluir, ver textos e imagens |
| USB | Teclado físico, microSD como unidade de disco e serial de registros |
| Bluetooth | Teclado físico com pareamento seguro e busca passiva de dispositivos |
| Infravermelho | Envio de códigos NEC e NEC estendido |
| Configurações | Data e hora, brilho, volume, inatividade, energia, rádios e perfil em JSON no cartão |
| Diagnóstico | Teclado, tela, áudio, bateria, rádios e memória |

**BadUSB** e **BadBLE** são apenas simulações visuais e não enviam teclas. Ainda estão em desenvolvimento os aplicativos, a busca e a conexão Wi-Fi, SpamBLE, os perfis de aparelhos do infravermelho, GPIO e os periféricos externos.

## Controles básicos

| Tecla | Ação |
|---|---|
| `,` `/` `;` `.` | Esquerda, direita, cima e baixo |
| Enter | Abrir ou confirmar |
| Esc (tecla de crase) ou Backspace | Voltar |
| `1` a `5` | Abrir uma categoria no menu principal |
| G0 | Bloquear ou desbloquear |

## Compilar e testar

Com o [ambiente instalado](docs/desenvolvimento.md#instalação-no-windows-x64), no PowerShell, na raiz do projeto:

```powershell
.\chorinho.cmd compilar
```

```powershell
.\chorinho.cmd testar
```

Esses comandos não gravam a placa. Antes da primeira gravação, faça o [backup da flash](docs/recuperacao.md) e siga as [instruções de gravação](docs/desenvolvimento.md#gravação-na-placa).

## Documentação

| Documento | Conteúdo |
|---|---|
| [Manual de uso](docs/manual.md) | Todas as telas, teclas e opções |
| [Arquitetura](docs/arquitetura.md) | Camadas, ciclo principal, concorrência, persistência e limitações |
| [Referência técnica](docs/referencia.md) | Implementação, limites e contratos de cada módulo |
| [Hardware e plataforma](docs/hardware.md) | Pinos, USB, partições e dependências |
| [Desenvolvimento](docs/desenvolvimento.md) | Instalação, comandos, testes, gravação e convenções |
| [Guia da interface](docs/interface.md) | Desenho, componentes e atualização parcial |
| [Desempenho](docs/desempenho.md) | Medição do custo das telas |
| [Preservação e recuperação](docs/recuperacao.md) | Backup e restauração da flash |
| [Especificação](docs/especificacao.md) | Escopo do MVP, situação dos requisitos e roteiro de validação |
| [Plano de refatoração](docs/plano-arquitetura.md) | Mudanças previstas na arquitetura |

O arquivo [chorinho.json](docs/chorinho.json) é o perfil de fábrica, pronto para copiar para o cartão.
