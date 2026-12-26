# Chorinho — especificação do MVP

**Alvo:** Cardputer v1.1, tela horizontal de 240 × 135 px.

Este documento registra o escopo planejado, os requisitos e o que falta para o MVP. Para o que o firmware faz hoje, consulte o [manual](manual.md), a [arquitetura](arquitetura.md) e a [referência técnica](referencia.md).

**Situação na versão 0.2.0-dev.** A fundação está implementada e falta a validação completa na placa. Além do escopo original, o firmware tem relógio, reprodutor de MP3 e WAV, gravador, teclado HID por USB e Bluetooth, transferências do microSD por USB e tela de bloqueio animada. Ainda não existem os aplicativos, a busca e a conexão Wi-Fi, os perfis de aparelhos do infravermelho, o painel de GPIO, o terminal, os comandos pela serial e o pipeline de CI. A [situação por requisito](#6-requisitos-funcionais-e-critérios-de-aceite) está na seção 6.

## 1. Visão e objetivo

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

## 2. Escopo

| Área | Entrega do MVP |
|---|---|
| Sistema | Boot, inicialização dos serviços, navegação, logs, recuperação |
| Interface | Cinco categorias, submenus, listas, detalhes, diálogos e entrada de texto |
| Apps | Catálogo, descoberta de manifestos no SD e execução declarativa mínima |
| Módulos | Acesso aos periféricos nativos e estados de disponibilidade |
| Ferramentas | Utilitários nativos de software e diagnóstico de hardware |
| Arquivo | Navegação e operações básicas no SD |
| Configurações | Brilho, volume, energia, informações e preferências persistentes |
| Engenharia | Build reproduzível, binário, testes e documentação |

### Fora do escopo inicial

- Interpretador de propósito geral (Lua, JavaScript etc.), execução de binários arbitrários, loja de apps e instalação pela internet.
- Multitarefa irrestrita e isolamento robusto entre processos.
- Módulos externos específicos, até confirmar hardware e interfaces.
- Funcionalidades avançadas de segurança, interferência de rádio, interceptação de tráfego ou testes em alvos não autorizados.
- Bootloader, RTOS e drivers próprios para recursos já atendidos pelas bibliotecas.
- Atualização OTA, interface web, serviços remotos e suporte a vários modelos.
- Editor de texto completo e temas customizáveis.

Não apresentar telas ou funcionalidades fictícias como operacionais.

## 3. Stack tecnológica

| Componente | Escolha | Finalidade |
|---|---|---|
| Linguagem | C++ | Firmware; dialeto suportado pelo toolchain |
| Framework | Arduino-ESP32 | APIs e integração com o hardware |
| Build | PlatformIO | Compilação, dependências e upload |
| IDE | VS Code | Desenvolvimento |
| Drivers | M5Cardputer, M5Unified | Abstração de periféricos |
| Gráficos | M5GFX | Interface leve, componentes próprios |
| Concorrência | FreeRTOS | Tarefas limitadas, somente quando necessário |
| Preferências | Preferences/NVS | Valores persistentes pequenos |
| Arquivos | SD/FS, FAT no microSD | Armazenamento removível |
| Apps | JSON declarativo | Manifesto e runtime mínimo |
| Wi-Fi | Arduino-ESP32 Wi-Fi | Descoberta, conexão e estado |
| BLE | NimBLE-Arduino | Descoberta, estado e teclado HID |
| IR | Driver RMT do ESP-IDF | Transmissão NEC |
| Testes | PlatformIO + Unity | Testes independentes de hardware |
| Versionamento | Git/GitHub | Código e releases |
| CI | GitHub Actions (ainda não configurado) | Build, testes e artefatos |
| Gravação | PlatformIO/esptool | Backup, upload e recuperação |

As versões em uso estão em [hardware e plataforma](hardware.md#dependências). Não escolher versões arbitrárias de dependências. Verificar compatibilidade com a revisão física e registrar versões efetivamente testadas. Não adicionar bibliotecas pesadas ou interpretadores sem necessidade comprovada. Lua poderá ser avaliada futuramente com medições de RAM, flash e execução.

## 4. Arquitetura

**Monólito modular**, com composição explícita e contratos simples. O diagrama e a tabela abaixo descrevem o alvo do MVP. A organização atual está na [arquitetura](arquitetura.md).

```text
Apps externos / Ferramentas nativas
                |
       Registro e API interna
                |
    UI / Navegação / Ciclo de vida
                |
       Serviços compartilhados
                |
  Módulos (Wi-Fi, BLE, IR, USB)
                |
    Drivers / M5Cardputer / M5GFX
                |
 Arduino-ESP32 / FreeRTOS / ESP32-S3
```

### Responsabilidades

| Componente | Responsabilidade |
|---|---|
| Core/System | Boot, ciclo de vida, erros e logs |
| Board/Drivers | Pinagem, teclado, display e recursos físicos |
| Navegacao | Pilha de telas, foco e retorno |
| Input | Traduzir eventos físicos em ações lógicas |
| UI | Layout, renderização e componentes |
| Settings | Defaults, validação e persistência |
| Storage | Montagem, leitura/escrita e validação de caminhos |
| Modules | Capacidades físicas, estados e operações canceláveis |
| AppRegistry | Descoberta, registro e catálogo de apps/ferramentas |
| AppRuntime | Execução declarativa mínima e encerramento |

### Princípios

- KISS, YAGNI, DRY, baixo acoplamento e alta coesão.
- Ferramentas consomem serviços; não manipulam diretamente pinos ou objetos globais.
- UI não executa esperas bloqueantes durante o desenho.
- Começar com loop cooperativo; criar tarefas FreeRTOS apenas quando justificadas.
- Um aplicativo/tela em primeiro plano; liberar recursos e cancelar atividades ao sair.
- Falhas de módulos opcionais não impedem o boot.
- Evitar containers de injeção, microserviços, banco de dados e hierarquias extensas.

### Estrutura

A estrutura atual está na [arquitetura](arquitetura.md#camadas). Ainda não existem o manifesto de demonstração (`data/apps/demo/manifest.json`), o roteiro de testes na placa (`docs/testes-hardware.md`) e os workflows de CI (`.github/workflows/`). Criar diretórios apenas quando houver implementação real. Os dados de demonstração devem ser copiados para o SD; gravar a flash não transfere automaticamente arquivos para o cartão.

## 5. Interface

### Identidade visual

Design original, minimalista e escuro. Alto contraste, ícones próprios (contornos animados nas categorias, com 64 px na seleção e 32 px nas vizinhas, e mapas de 8 × 8 nas listas, ampliados para 16 px), texto curto e destaque inequívoco de seleção.

As cores ficam em `src/ui/Tema.h` no formato RGB565. Os valores hexadecimais são aproximados.

| Elemento | Constante | RGB565 | Cor |
|---|---|---|---|
| Fundo | `fundo` | 0x0882 | #0D1117 |
| Texto | `texto` | 0xE77E | #E6EDF3 |
| Texto secundário | `secundario` | 0x8CB3 | #8B949E |
| Seleção | `destaque` | 0x3DFF | #38BDF8 |
| Título e atenção | `titulo` | 0xFD20 | #FFA600 |
| Dica do rodapé | `dica` | 0xFFFF | #FFFFFF |
| Ativo e sucesso | `ativo` | 0x47EC | #42FF63 |
| Erro e ação destrutiva | `perigo` | 0xF986 | #FF3031 |
| Paisagem do bloqueio | `paisagem` | 0x1AD1 | #19598C |
| Item desabilitado | `desabilitado` | 0x7BEF | #7B7D7B |

Evitar efeitos pesados e uso desnecessário de buffer de tela inteira. Verificar acentos do português e legibilidade no visor real.

### Layout 240 × 135

| Região | Posição |
|---|---|
| Cabeçalho: título e status | Linhas 0 a 19 |
| Separador | Linha 20 |
| Conteúdo | A partir da linha 21 |
| Comandos contextuais | Uma linha de texto na borda inferior |

As medidas ficam em `src/ui/Layout.h` e são detalhadas no [guia da interface](interface.md). Listas com quatro linhas visíveis, rolagem vertical, texto truncado ou quebrado de forma legível. Não exibir valores fictícios de bateria. O rodapé pode ser ocultado quando não informa uma ação útil.

### Menu principal

Carrossel horizontal circular de cinco categorias: **Apps, Módulos, Ferramentas, Arquivo e Configurações**. Exibir a seleção central ampliada e as categorias vizinhas, com ícones em contorno (azul na seleção, cinza nas vizinhas) e nomes abaixo. Somente o ícone selecionado é animado, em um ciclo curto e contínuo. Ao navegar, os ícones deslizam por 240 ms e mudam de tamanho e de cor, e os nomes trocam imediatamente. Manter hora e bateria no topo. Preservar o foco ao voltar.

Usar laranja no título da categoria ativa e alinhá-lo à esquerda no cabeçalho do submenu, sem hora nem bateria. Manter **Voltar** na primeira linha. Em Configurações → Tela e Notificação, as setas verticais selecionam o ajuste e as horizontais alteram o brilho (5% a 100%), o volume (0% a 100%), o prazo de inatividade ou o início na tela de bloqueio (Não por padrão). O áudio tem prévia sonora, exceto em 0%. Enter salva os quatro valores na NVS e Esc cancela. G0 alterna o bloqueio. Rótulos longos deslizam somente quando selecionados, mantendo ícone e valor fixos. Configurações → Energia reúne Reiniciar e Consultar Bateria. A consulta mostra o percentual estimado, a tensão, o estado de carga e a comunicação USB. A primeira tecla restaura o painel sem executar ações. Os serviços ativos continuam com a tela apagada. Configurações → Conectividade alterna Wi-Fi em modo estação e o controlador BLE, com efeito imediato, preferências independentes na NVS e ambos desligados por padrão. Configurações → Data e Hora permite ajustar o relógio. O submenu Armazenamento reúne restauração das preferências, perfis e formatação do cartão SD. Reiniciar, restaurar e formatar exigem confirmação com Cancelar selecionado inicialmente. O mesmo vale para exportar e importar o [perfil JSON](chorinho.json) no cartão SD. A importação valida os dados antes de substituir o perfil na NVS e reiniciar. Configurações → Sobre exibe firmware, CPU, heap interno e capacidade da flash. As opções ainda sem implementação podem receber foco, mas ficam desabilitadas com o aviso “Em desenvolvimento”.

### Hierarquia

```text
Menu principal
├── Apps
│   ├── Instalados
│   └── Gerenciar (atualizar catálogo, remover)
├── Módulos
│   ├── Wi-Fi
│   ├── Bluetooth
│   │   ├── Enumerar (nome anunciado, endereço e RSSI)
│   │   ├── Teclado (digitação física via BLE)
│   │   ├── BadBLE (prévia e simulação visual local)
│   │   └── SpamBLE (em desenvolvimento)
│   ├── Infravermelho (TV, som, ar-condicionado e envio de código NEC)
│   ├── USB
│   │   ├── Transferências (microSD como unidade de disco)
│   │   ├── Teclado (digitação pelo cabo USB)
│   │   └── BadUSB (prévia e simulação local de texto em /scripts)
│   ├── GPIO / Expansão
│   └── Periféricos externos
├── Ferramentas
│   ├── Relógio (alarmes, cronômetro, temporizador e Pomodoro)
│   ├── Reprodutor de áudio (MP3 e WAV PCM em /audio e subpastas)
│   ├── Gravador (espectro do microfone e gravação WAV em /audio)
│   └── Diagnóstico
├── Arquivo
│   ├── Cartão SD
│   └── Interno (informações)
└── Configurações
    ├── Data e Hora
    ├── Tela e Notificação
    │   ├── Brilho (%)
    │   ├── Áudio (%)
    │   ├── Apagar tela após
    │   └── Iniciar na tela de bloqueio (Sim/Não)
    ├── Energia
    │   ├── Reiniciar
    │   └── Consultar Bateria
    ├── Armazenamento
    │   ├── Ler do SD
    │   ├── Salvar no SD (cria /audio e /scripts se necessário)
    │   ├── Restaurar padrões
    │   └── Formatar cartão SD
    ├── Conectividade
    └── Sobre
```

Módulos exibem o estado e disponibilizam capacidades físicas. Ferramentas executam tarefas por meio desses serviços. Apps são extensões independentes. Não duplicar implementações; itens indisponíveis devem ser omitidos ou desabilitados com motivo.

### Navegação

| Ação | Controle lógico |
|---|---|
| Mover | Direcionais ou combinação Fn correspondente |
| Confirmar | Enter |
| Voltar/cancelar | Esc ou equivalente físico |
| Menu principal | Atalho configurável |
| Apagar | Backspace |
| Texto | Teclado físico |
| Atualizar | Ação contextual na tela |

Verificar o mapeamento físico da revisão. Distinguir pressionamento, soltura e repetição. Atalhos não devem interferir com digitação. Preservar o foco ao voltar; confirmar ações destrutivas.

### Componentes reutilizáveis

Cabeçalho, grade de apps, lista rolável, painel de detalhes, diálogo de confirmação, campo de texto, indicador de progresso, notificação e visualizador de texto.

## 6. Requisitos funcionais e critérios de aceite

**P0:** fundação. **P1:** recursos nativos. **P2:** extensibilidade mínima. As três etapas integram o MVP e devem ser implementadas nessa ordem. A coluna de situação trata apenas do código e não substitui a [validação na placa](#validação-no-cardputer).

| ID | Prioridade | Requisito / aceite | Situação no código |
|---|---|---|---|
| RF01 | P0 | Boot com bootloader padrão; inicializar display, teclado e serviços necessários; chegar ao menu mesmo sem SD ou conectividade. | Implementado |
| RF02 | P0 | Apresentar exatamente as cinco categorias; seleção clara e navegação pelo teclado. | Implementado |
| RF03 | P0 | Abrir telas, voltar, manter foco coerente e cancelar atividades. | Implementado |
| RF04 | P0 | Listas, detalhes, diálogo, entrada de texto, progresso e feedback de erros; sem cortes. | Implementado |
| RF05 | P0 | Ler teclas, modificadores e repetição sem disparos acidentais. | Parcial. Sem repetição automática ao manter a tecla |
| RF06 | P0 | Validar e persistir brilho/volume suportados; aplicar e restaurar defaults com confirmação. | Implementado |
| RF07 | P0 | Montar SD, mostrar estado/espaço quando suportado, tratar ausência e oferecer nova tentativa. | Implementado |
| RF08 | P0 | Navegar em diretórios, criar pasta, renomear, copiar/mover e excluir arquivos com confirmação; tratar colisão, nome inválido, espaço insuficiente e mídia removida. | Implementado. Copiar e mover valem só para arquivos |
| RF09 | P0 | Visualizar texto com leitura limitada; não carregar arquivos grandes integralmente. Memória interna mostra informações, não expõe NVS ou memória bruta. | Implementado |
| RF10 | P0 | Mostrar versão, revisão configurada, heap livre/mínimo, flash e estado dos periféricos; bateria apenas quando leitura confiável. | Parcial. A revisão da placa aparece só na serial |
| RF11 | P0 | Logs seriais de boot, erros e operações relevantes, sem segredos. | Parcial. Sem níveis nem registro das operações no SD |
| RF12 | P0 | Retorno ao menu após falha recuperável; reinício controlado e procedimento documentado de recuperação. | Implementado |
| RF13 | P1 | Ativar/desativar Wi-Fi; buscar redes e mostrar SSID, RSSI, canal e autenticação quando informados pelo SDK. | Parcial. Liga e desliga, sem busca |
| RF14 | P1 | Conectar a rede própria/autorizada, mostrar estado e IP, desconectar. Não registrar senha ou persistir credencial por padrão; verificar comportamento do SDK. | Não iniciado |
| RF15 | P1 | Ativar/desativar BLE; descobrir anunciantes, listar nome/endereço quando disponíveis e RSSI; limitar resultados, duração e permitir cancelar. | Implementado |
| RF16 | P1 | Transmitir um código IR conhecido, selecionado e confirmado para aparelho próprio; não depender de receptor inexistente. | Implementado para NEC. Grades sem perfis |
| RF17 | P1 | Exibir capacidades GPIO/expansão validadas da revisão; não ativar pinos desconhecidos; preparar integração externa. | Não iniciado |
| RF18 | P1 | Comunicação USB serial para logs/comandos; conectar/desconectar sem bloquear o sistema. | Parcial. Registros sem comandos |
| RF19 | P1 | Ajustar volume, reproduzir teste curto em volume seguro e exibir disponibilidade do microfone; sem gravação automática. | Implementado |
| RF20 | P1 | Terminal restrito a comandos internos: help, version, status, storage, clear e exit; sem shell arbitrário. | Não iniciado |
| RF21 | P1 | Ajustar brilho/timeout e realizar suspensão simples da tela quando suportada; restaurar por entrada. | Implementado |
| RF22 | P2 | Descobrir manifestos em /apps do SD; validar campos, tamanho, ID, tipo e versão; lidar com inválidos sem travar. | Não iniciado |
| RF23 | P2 | Abrir aplicativo declarativo com título/texto, permitir voltar e liberar recursos; incluir exemplo instalável copiando manifesto. | Não iniciado |
| RF24 | P2 | Atualizar catálogo e remover app com confirmação, somente dentro da pasta de apps validada. | Não iniciado |
| RF25 | P2 | Contrato interno documentado e versionado para registro, navegação e ciclo de vida; rejeitar apps incompatíveis. | Não iniciado |

### Limites funcionais

Ponto de acesso Wi-Fi, GATT BLE além do teclado HID, comunicação UDP/TCP/HTTP, PWM, I2C/SPI/UART completos e editor de texto são evoluções posteriores. GPIO/expansão é diagnóstico e integração preparada no MVP; leitura/escrita efetiva requer pinagem e dispositivo confirmados. Não criar comandos que retornem sucesso fictício.

## 7. Extensibilidade: aplicativos

### Tipos

| Tipo | Entrega | Papel |
|---|---|---|
| Sistema | Flash | Núcleo do firmware |
| Módulo | Firmware/driver | Expõe uma capacidade |
| Ferramenta | Firmware | Utiliza serviços nativos |
| App | Cartão SD | Extensão carregada após instalação manual |

### Implementação mínima

Para comprovar apps adicionáveis sem recompilação, implementar um **runtime declarativo**: o firmware abre uma tela definida por um manifesto JSON. Não interpreta código geral. Isso reduz riscos e esforço do desenvolvedor solo; Lua ou outra linguagem será avaliada posteriormente.

```text
/apps/
└── demo/
    └── manifest.json
```

```json
{
  "id": "demo",
  "name": "Demo",
  "version": "1.0.0",
  "api_version": 1,
  "type": "declarative",
  "permissions": [],
  "screen": {
    "title": "Olá",
    "text": "Aplicativo carregado do cartão SD."
  }
}
```

- ID único, slug simples, nome e valores limitados.
- Rejeitar esquemas/tipos/versões incompatíveis e caminhos com travessia ou absolutos.
- Limites iniciais sugeridos: manifesto até 4 KiB, catálogo de até 32 apps e texto de até 512 caracteres; ajustar após medição.
- Não carregar binários, scripts ou bibliotecas arbitrárias.
- Usar ícone padrão; copiar/excluir app pela estrutura validada de diretório.
- Instalação manual pelo SD, atualização do catálogo pelo firmware.

### Ciclo de vida

```text
Descobrir → Validar → Registrar → Abrir → Eventos
                                   |
                              Encerrar/falhar
                                   |
                          Liberar recursos → Menu
```

Contrato comum com abertura, recebimento de eventos, renderização/atualização e encerramento. Ferramentas nativas podem utilizar o mesmo registro.

### Futuro sistema de apps

API versionada para tela, teclado, armazenamento, rádio, temporizadores e serviços selecionados. Capabilities concedidas explicitamente, acesso limitado a arquivos do app, controle de recursos, tratamento de falhas. Considerar Lua após benchmark; não prometer isolamento forte, pois controles de software não substituem separação robusta entre processos. O runtime declarativo do MVP não autoriza acesso privilegiado.

## 8. Requisitos não funcionais

Metas quantitativas são propostas e precisam ser medidas no dispositivo.

| ID | Categoria | Requisito e critério |
|---|---|---|
| RNF01 | Desempenho | Meta de boot ≤ 3 s até menu em condições usuais; SD lento/radio não deve bloquear indefinidamente. |
| RNF02 | Latência | Meta de resposta local ≤ 100 ms. Operações demoradas com progresso, timeout e cancelamento quando possível. |
| RNF03 | Memória | Medir heap livre e mínimo, evitar buffers grandes e alocação baseada em entrada não validada. |
| RNF04 | Flash | Meta de ocupação ≤ 80% da partição de app, não da flash bruta. |
| RNF05 | Energia | Desativar rádio/periféricos desnecessários; ajustar brilho e inatividade. |
| RNF06 | Usabilidade | Layout 240 × 135 legível, português com acentos, foco visível e retorno consistente. |
| RNF07 | Manutenibilidade | Código coeso, módulos independentes, configuração de placa centralizada. |
| RNF08 | Extensibilidade | Adicionar app declarativo sem recompilar; contrato interno versionado. |
| RNF09 | Confiabilidade | Tratar ausência de SD, falha de periféricos, manifestos e conexão sem congelar navegação. |
| RNF10 | Recuperação | Reinício controlado e procedimento de reinstalação; não desabilitar watchdog para mascarar falhas. |
| RNF11 | Segurança | Validar entradas, tamanhos e caminhos; confirmar ações destrutivas; sem código arbitrário no MVP. |
| RNF12 | Privacidade | Sem telemetria; não registrar credenciais ou informações sensíveis. |
| RNF13 | Compatibilidade | Revisão física documentada e dependências fixadas após validação. |
| RNF14 | Testabilidade | Testes unitários independentes de hardware e roteiro de integração manual. |
| RNF15 | Reprodutibilidade | Build local/CI coerente e artefato identificado por versão. |
| RNF16 | Documentação | README, instruções de instalação/recuperação, API e limitações atualizados. |
| RNF17 | Sustentabilidade | Evitar complexidade e dependências desnecessárias em projeto individual. |

## 9. Plano de execução para o Codex

Uma etapa só é marcada depois da validação na placa. O andamento do código está na seção 6.

### Etapa 0 — Ambiente

- [x] Configurar o perfil do Cardputer v1.1 e os testes nativos.
- [x] Validar a cópia integral da flash antes de gravar o diagnóstico.
- [x] Adotar o nome Chorinho e manter o código próprio em português.
- [x] Confirmar na placa a orientação horizontal de 240 × 135 px.
- [ ] Validar na placa as teclas de direção, confirmação e retorno.

### Etapa 1 — Fundação (P0)

- [ ] Entry point com boot padrão e inicialização segura dos serviços.
- [ ] Drivers oficiais, logger, input, configurações.
- [ ] Validar componentes visuais, menu horizontal e navegação na placa.
- [ ] SD, gerenciador de arquivos e visualizador de texto limitado.
- [ ] Diagnóstico, ajustes e recuperação.
- [ ] Build e testes locais.

### Etapa 2 — Módulos e ferramentas (P1)

- [ ] Wi-Fi e BLE com estados, listas limitadas e cancelamento.
- [ ] IR de aparelho próprio, USB serial, terminal, áudio e energia.
- [ ] Diagnóstico de capacidades reais da expansão.
- [ ] Compartilhar serviços entre telas e revisar tratamento de falhas.
- [ ] Build, testes e relatório de uso de memória.

### Etapa 3 — Apps (P2)

- [ ] Registro de aplicativos e contrato de ciclo de vida.
- [ ] Descoberta, validação e catálogo de manifestos.
- [ ] Tela declarativa mínima e app demo para SD.
- [ ] Atualização de catálogo, remoção protegida e retorno seguro.
- [ ] Testes de manifesto e caminhos, documentação da versão da API.

### Etapa 4 — Entrega

- [ ] Pipeline GitHub Actions: build, testes e binário.
- [ ] Registrar caminhos de binários, versões e configurações.
- [ ] Documentar build, gravação, recuperação, exemplo de app e roadmap.
- [ ] Testar hardware somente com revisão, porta e autorização de gravação confirmadas.
- [ ] Registrar requisitos atendidos, limitações e testes que dependem do dispositivo.

## 10. Estratégia de testes

### Automatizados

As suítes existentes estão em [desenvolvimento](desenvolvimento.md#testes). A lista abaixo é o alvo do MVP. Manifestos e terminal ainda não têm código nem testes.

- Navegação e seleção, retorno no limite da pilha.
- Defaults, validação de preferências, valores inválidos.
- Manifestos válidos, malformados, duplicados, grandes e incompatíveis.
- Caminhos inválidos, proteção contra travessia de diretórios, colisão de nomes.
- Estados de módulos, cancelamento/timeout com adaptadores de teste quando viável.
- Terminal: comandos conhecidos, inválidos e entradas grandes.

Testes nativos não comprovam comunicação física.

### Validação no Cardputer

| Teste | Resultado esperado |
|---|---|
| Boot sem SD | Menu operante, ausência sinalizada |
| Boot com SD | Montagem e catálogo |
| Navegação | Foco correto, texto legível, retorno |
| Configurações | Valor aplicado e persistido após reinício |
| Arquivos de teste | Criar/navegar/copiar/mover/renomear/excluir |
| SD indisponível/removido | Falha tratada e nova tentativa |
| Wi-Fi próprio | Descobrir, conectar, desconectar e cancelar |
| BLE autorizado | Descobrir, exibir detalhes e cancelar |
| Repouso | Medir a corrente com a tela ligada e apagada sob a mesma carga de trabalho. Confirmar áudio, captura, SD, HID, BLE, IR e alarmes após ciclos de apagar e acordar. |
| Bateria | Comparar a tensão e o percentual no diagnóstico e em Energia. Conferir estabilidade com brilho e áudio em uso. Conectar USB de dados e conferir que o aviso de bateria baixa permanece até o nível de recuperação, mesmo com USB ativo ou indício de carga. |
| IR | Ver checklist abaixo para formulário NEC e controles |
| Áudio | Teste curto com volume adequado |
| USB | Serial CDC e teclado físico HID |
| Transferências USB | Copiar nos dois sentidos, ejetar no computador e reabrir o cartão no explorador. Repetir com encerramento por Esc e Enter |
| Interrupções | Conferir a [tabela de efeitos](arquitetura.md#o-que-cada-interrupção-afeta) do bloqueio, dos avisos e da tela apagada |
| App válido | Copiar novo manifesto ao SD, atualizar, abrir e sair sem recompilar |
| App inválido | Rejeição sem travar |
| Uso repetido | Alternar ferramentas e observar heap mínimo/estabilidade |
| Reiniciar | Menu e configurações recuperados |

#### Checklist de Infravermelho (RF16)

- [ ] No Cardputer v1.1, abrir as três grades. Conferir foco azul, rótulos legíveis e comandos sem perfil em cinza com motivo. Conferir que Enter sobre um comando sem perfil não inicia transmissão.
- [ ] Em **Enviar código**, alternar entre NEC e NEC estendido, digitar com o teclado físico e conferir que valores inválidos bloqueiam o envio. Conferir Cancelar como seleção inicial e Esc preservando os campos.
- [ ] Confirmar um comando NEC conhecido em aparelho próprio. Observar **Enviando…** e **Enviado**, verificar a reação do aparelho e registrar firmware, modelo, variante NEC, endereço, comando e efeito observado.
- [ ] Repetir o envio com o indicador RGB verde ativo e conferir que o indicador e o IR continuam funcionando.
- [ ] Em bancada, conferir que cancelar interrompe um quadro ainda ativo e que um novo envio funciona em seguida. Com falha de inicialização induzida em bancada, conferir boot normal, indicação de indisponibilidade e envio bloqueado.
- [ ] Com os perfis definidos, conferir no aparelho próprio todos os comandos mapeados, inclusive o ajuste e envio da temperatura do ar-condicionado.

Validação física pendente. O firmware desta etapa aguarda os modelos dos aparelhos para mapear os controles das grades.

## 11. Build, gravação e recuperação

Consulte os comandos em [desenvolvimento](desenvolvimento.md) e o [procedimento de recuperação](recuperacao.md). Confira o uso de memória e as partições geradas antes de gravar.

Antes de gravar:
1. Confirmar revisão física, porta e autorização expressa para substituir o firmware existente.
2. Fazer backup da flash atual com esptool compatível, se permitido pelo dispositivo. Conferir tamanho/checksum e preservar privadamente: pode conter dados sensíveis.
3. Registrar procedimento de recuperação do fabricante e firmware de restauração.
4. Gravar somente o build correspondente à revisão e configuração validada.
5. Não apagar toda a flash desnecessariamente nem alterar eFuses, secure boot ou flash encryption.
6. Em caso de falha, seguir modo de gravação/recuperação documentado para a revisão.

Sem autorização ou dispositivo disponível, limitar ao build/testes locais e fornecer instruções ao usuário.

## 12. Definição de pronto

- [ ] Compila para perfil de placa confirmado e passa nos testes disponíveis.
- [ ] Cinco categorias do menu exibidas e navegáveis.
- [ ] Boot independente de SD e rádio.
- [ ] Recursos acessados por contratos compartilhados.
- [ ] RF01–RF25 atendidos ou bloqueios específicos claramente registrados (não marcar incompletos como prontos).
- [ ] App declarativo executa a partir de manifesto no SD sem recompilar.
- [ ] Operações tratam erros, limites e cancelamento; ações destrutivas confirmadas.
- [ ] Metas de desempenho e memória medidas quando possível; desvios informados.
- [ ] Binários, documentação, limitações e checklist de hardware disponíveis.

**Compilado não significa testado no dispositivo.** Declarar o MVP validado fisicamente somente após executar o checklist real. Se a sessão não permitir concluir algum item, registrar exatamente o que falta em vez de ampliar ou reduzir silenciosamente o escopo.

## 13. Backlog pós-MVP

- Runtime interpretado (avaliar Lua ou alternativa leve).
- API de permissões, limites de execução, pacotes e atualização de apps.
- Wi-Fi AP, outros serviços GATT, comunicação de dados e periféricos próprios.
- Editor de texto.
- GPIO, PWM, I2C, SPI e UART validados.
- Receptor IR, NFC/RFID, Sub-GHz, LoRa e GPS mediante hardware adequado.
- Temas, OTA, suporte a outras placas e distribuição de apps.
- Otimizações de energia, RAM e flash orientadas por medições.

## 14. Referências técnicas

- [Cardputer original](https://docs.m5stack.com/en/core/Cardputer)
- [Cardputer v1.1](https://docs.m5stack.com/en/core/Cardputer_v1.1)
- [Cardputer-Adv](https://docs.m5stack.com/en/core/Cardputer-Adv)
- [Biblioteca M5Cardputer](https://github.com/m5stack/M5Cardputer)
- [M5Unified](https://github.com/m5stack/M5Unified)
- [M5GFX](https://github.com/m5stack/M5GFX)
- [ESP32-S3 / ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/)
- [Esptool](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/)

Verificar a documentação vigente e licenças das dependências antes de implementar.

## 15. Instrução para iniciar a sessão Codex

> Utilize este documento como especificação do MVP. Inspecione primeiro o repositório e confirme a revisão física. Implemente P0 → P1 → P2, mantendo o projeto compilável e evitando abstrações desnecessárias. Execute testes após mudanças relevantes. Não adicione funcionalidades do backlog ao MVP, não invente capacidades do hardware e não grave o dispositivo sem autorização. Em caso de bloqueio, avance nas partes independentes e sinalize o que precisa ser confirmado. No final, apresente código criado, requisitos atendidos, resultado de build/testes, caminhos dos binários, limitações e próximos passos para validação física.
