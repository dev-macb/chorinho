# Manual de uso

O que o Chorinho `0.2.0-dev` faz hoje, tela por tela. Esta página cobre a navegação comum a todo o aparelho. Cada recurso tem a própria página:

| Página | Assunto |
|---|---|
| [Apps](apps.md) | Instalação pelo microSD, Ventura, Chaveiro e gerenciamento |
| [Tela de bloqueio](bloqueio.md) | Cenas, notificações e efeito do bloqueio |
| [Infravermelho](infravermelho.md) | Envio de código e perfis de TV, som e ar-condicionado |
| [Wi-Fi](wifi.md) | Busca e conexão a redes |
| [Bluetooth](bluetooth.md) | Busca de dispositivos e teclado sem fio |
| [USB](usb.md) | Transferência de arquivos e teclado pelo cabo |
| [Scripts](scripts.md) | Prévia e simulação do BadUSB e do BadBLE |
| [Áudio](audio.md) | Reprodutor e gravador |
| [Relógio](relogio.md) | Alarmes, cronômetro, temporizador e Pomodoro |
| [Diagnóstico](diagnostico.md) | Testes dos componentes |
| [Arquivos](arquivos.md) | Cartão SD e memória interna |
| [Configurações](configuracoes.md) | Ajustes, energia, perfil no cartão e rádios |

## Início

Depois do banner e da animação do cachorro, que duram cerca de três segundos, o aparelho abre o menu principal ou a tela de bloqueio, conforme **Iniciar na tela de bloqueio**. A categoria selecionada aparece maior no centro, com o ícone animado, entre as duas vizinhas. Os cinco marcadores indicam a posição no carrossel. O aparelho inicia normalmente sem cartão SD e com os rádios desligados.

## Controles

| Tecla | Ação |
|---|---|
| `,` e `/` (setas esquerda e direita) | Percorrer Apps, Módulos, Ferramentas, Arquivo e Configurações, com retorno circular |
| `;` e `.` (cima e baixo) | Percorrer as opções do submenu |
| `1` a `5` | Abrir Apps, Módulos, Ferramentas, Arquivo ou Configurações diretamente no menu principal |
| G0 | Mostrar o disfarce ou voltar à tela anterior |
| Enter | Abrir a categoria, confirmar a opção ou salvar o ajuste |
| Esc (tecla de crase) ou Backspace | Voltar um nível mantendo a seleção |

O título da categoria ativa aparece em laranja no carrossel e à esquerda no cabeçalho do submenu, sem hora nem bateria. **Voltar** é sempre a primeira opção, mas o menu abre com a segunda selecionada. As listas de arquivos do cartão começam em **Voltar**. Quando o texto do item selecionado ultrapassa o espaço disponível, ele desliza com pausas no início e no fim. O ícone e o valor ficam fixos. As opções ainda indisponíveis mostram “Em desenvolvimento”. No menu principal, o cabeçalho mostra a hora centralizada e a barra de bateria à direita, sem porcentagem. A hora aparece como `--:--` até que o relógio seja ajustado. Ajuste a hora em **Configurações → Data e Hora**. Quando o nível da bateria está indisponível, a barra mostra um traço cinza. Com USB de dados conectado ou carga detectada, o ícone USB aparece em azul na pilha à esquerda da hora, também na tela de bloqueio. No cabeçalho do Teclado USB, o ícone fica laranja quando a sessão está ativa.

## Mapa dos menus

Os itens marcados com ◌ aparecem no menu e mostram “Em desenvolvimento”.

| Categoria | Itens |
|---|---|
| **1. [Apps](apps.md)** | Instalados, Gerenciar |
| **2. Módulos** | Wi-Fi, Bluetooth, Infravermelho, USB, GPIO / Expansão ◌, Periféricos externos ◌ |
| Módulos → Infravermelho | Enviar código, Controles, TV-B-Gone, Módulos externos ◌ |
| Módulos → Bluetooth | Enumerar, Teclado, BadBLE, SpamBLE ◌ |
| Módulos → USB | Transferências, Teclado, BadUSB |
| **3. Ferramentas** | Relógio, Reprodutor de áudio, Gravador, Diagnóstico |
| **4. Arquivo** | Cartão SD, Interno |
| **5. Configurações** | Data e Hora, Tela e Notificação, Energia, Armazenamento, Conectividade, Sobre |
