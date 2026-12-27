# Projeto

Escopo planejado para o MVP e o que falta para concluí-lo. O estado atual do firmware está no [manual](../manual/README.md) e na [arquitetura](../arquitetura/README.md).

- [Requisitos](requisitos.md): critérios de aceite, situação e metas.
- [Aplicativos](aplicativos.md): extensões Lua pelo microSD e API pública.
- [Plano de execução](plano.md): etapas, definição de pronto e backlog.
- [Módulo Wi-Fi](modulo-wifi.md): plano da busca e da conexão a redes.
- [Refatoração](refatoracao.md): entregas da arquitetura, resultado do GitHub Actions e validações pendentes.

## Situação na versão 0.2.0-dev

A fundação está implementada e falta a validação completa na placa. Além do escopo original, o firmware tem relógio, reprodutor de MP3 e WAV, gravador, teclado HID por USB e Bluetooth, transferências do microSD por USB e tela de bloqueio animada.

O módulo Apps carrega programas Lua do microSD e inclui exemplos para a API 1. A [busca e a conexão Wi-Fi](modulo-wifi.md) estão implementadas e aguardam validação na placa. O painel de GPIO, o terminal e os comandos pela serial seguem no escopo futuro.

## Visão e objetivo

Desenvolver um firmware próprio para o M5 Cardputer, inspirado no propósito de plataformas multifuncionais como Bruce e Flipper Zero, com arquitetura e identidade visual originais.

O firmware será uma **plataforma extensível**: um sistema principal, módulos de acesso ao hardware, ferramentas nativas e aplicativos adicionáveis posteriormente, sem modificar continuamente o núcleo.

O projeto será desenvolvido e mantido por uma única pessoa, com apoio do Codex. Priorizar simplicidade, confiabilidade, reutilização de bibliotecas, desenvolvimento incremental e baixo custo de manutenção. Não copiar código, layout, ícones ou assets de produtos existentes; respeitar licenças de dependências.

### Objetivo do MVP

Disponibilizar um firmware compilável e testável no Cardputer, com inicialização, interface navegável, acesso aos recursos físicos, armazenamento, configurações, ferramentas essenciais e uma primeira demonstração de aplicativo externo.

### Premissas e limites

- ESP32-S3, tela de 240 × 135 px, teclado físico, 8 MB de flash, cartão microSD, Wi-Fi 2,4 GHz, BLE, emissor IR, áudio e USB.
- 512 KB de SRAM interna no chip; parte é utilizada pelo framework e pelos drivers. Não presumir PSRAM.
- Revisão física confirmada pelo usuário em 21/12/2026 — Cardputer v1.1. Verificar a pinagem dessa revisão antes de definir o perfil de hardware; não adivinhar conexões ou capacidades.
- Wi-Fi e BLE compartilham recursos de rádio. Não exigir uso simultâneo no MVP.
- NFC, RFID, Sub-GHz, LoRa, GPS e recepção IR exigem hardware adicional.
- Bluetooth Classic e Wi-Fi 5 GHz não estão disponíveis nativamente.
- Operações destinadas a dispositivos, redes e ambientes próprios/autorizados.
- Sem dependência de nuvem, servidor remoto ou assinatura.

## Escopo

| Área | Entrega do MVP |
|---|---|
| Sistema | Boot, inicialização dos serviços, navegação, logs, recuperação |
| Interface | Cinco categorias, submenus, listas, detalhes, diálogos e entrada de texto |
| Apps | Catálogo, manifesto, execução Lua, API 1 versionada e gerenciamento no microSD |
| Módulos | Acesso aos periféricos nativos e estados de disponibilidade |
| Ferramentas | Utilitários nativos de software e diagnóstico de hardware |
| Arquivo | Navegação e operações básicas no SD |
| Configurações | Brilho, volume, energia, informações e preferências persistentes |
| Engenharia | Build reproduzível, binário, testes e documentação |

### Fora do escopo inicial

- Outros ambientes de execução, binários externos, loja de apps e instalação pela internet.
- Multitarefa irrestrita e isolamento robusto entre processos.
- Módulos externos específicos, até confirmar hardware e interfaces.
- Funcionalidades avançadas de segurança, interferência de rádio, interceptação de tráfego ou testes em alvos não autorizados.
- Bootloader, RTOS e drivers próprios para recursos já atendidos pelas bibliotecas.
- Atualização OTA, interface web, serviços remotos e suporte a vários modelos.
- Editor de texto completo e temas customizáveis.

Não apresentar telas ou funcionalidades fictícias como operacionais.

## Princípios

- KISS, YAGNI, DRY, baixo acoplamento e alta coesão.
- Ferramentas consomem serviços; não manipulam diretamente pinos ou objetos globais.
- UI não executa esperas bloqueantes durante o desenho.
- Começar com loop cooperativo; criar tarefas FreeRTOS apenas quando justificadas.
- Um aplicativo/tela em primeiro plano; liberar recursos e cancelar atividades ao sair.
- Falhas de módulos opcionais não impedem o boot.
- Evitar containers de injeção, microserviços, banco de dados e hierarquias extensas.
