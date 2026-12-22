# Chorinho

Firmware para o **M5Stack Cardputer v1.1**, com tela horizontal de 240 × 135 px.

Na versão `0.2.0-dev`, o banner e a animação do cachorro dão lugar ao menu horizontal. A categoria selecionada aparece maior no centro, entre as duas vizinhas. Os cinco marcadores indicam a posição no carrossel.

## Controles

| Tecla | Ação |
|---|---|
| `,` e `/` (setas esquerda e direita) | Percorrer Apps, Módulos, Ferramentas, Arquivo e Configurações, com retorno circular |
| `;` e `.` (cima e baixo) | Percorrer as opções do submenu |
| Enter | Abrir a categoria ou confirmar **Voltar** |
| Esc (tecla de crase) ou Backspace | Voltar ao menu principal mantendo a seleção |

O título da categoria ativa aparece em laranja no carrossel e à esquerda no cabeçalho do submenu, sem hora nem bateria. **Voltar** é sempre a primeira opção. As outras opções mostram “Em desenvolvimento” e ainda não executam ações. No menu principal, o cabeçalho mostra a hora centralizada e a barra de bateria à direita, sem porcentagem. A hora aparece como `--:--` até que o relógio seja ajustado. A sincronização ainda não foi implementada. Se a leitura de bateria for inválida, a barra fica vazia com contorno cinza.

## Uso diário

No PowerShell, na raiz do projeto:

```powershell
.\chorinho.cmd testar
.\chorinho.cmd compilar
.\chorinho.cmd portas
```

- **testar** executa quatro testes simulados do backup, três da sequência de abertura e sete de navegação.
- **compilar** gera `.pio/build/cardputer/firmware.bin`. Esse arquivo contém somente a aplicação.
- **portas** lista os dispositivos seriais.

Nenhum desses comandos grava a placa. O primeiro uso baixa as dependências do [PlatformIO](platformio.ini). Em uma instalação nova, compile antes de testar para obter o esptool.

## Instalação no Windows x64

Instale Python 3.12 e [MSYS2](https://www.msys2.org/) com o WinGet:

```powershell
winget install -e --id Python.Python.3.12 --scope user
winget install -e --id MSYS2.MSYS2
```

No terminal MSYS2 UCRT64, execute `pacman -S --needed mingw-w64-ucrt-x86_64-gcc`. O script pressupõe o caminho padrão `C:\msys64\ucrt64\bin`. Para outra instalação, inclua a pasta dos compiladores no PATH antes de rodar a suíte.

Na raiz do projeto, abra um novo PowerShell:

```powershell
& "$env:LOCALAPPDATA\Programs\Python\Python312\python.exe" -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements-dev.txt
.\chorinho.cmd compilar
.\chorinho.cmd testar
```

## Verificação na placa

Antes de gravar, confira o [backup e a recuperação](docs/recuperacao.md). Com autorização e a porta confirmada, use:

```powershell
$porta = Read-Host "Porta do Cardputer"
.\.venv\Scripts\pio.exe run -e cardputer -t upload --upload-port $porta
```

Após reiniciar, confira o banner, a animação e os cinco ícones do menu. Verifique os acentos dos nomes, a barra de status e a passagem circular nos dois sentidos. Abra cada categoria e confirme que **Voltar** restaura a seleção. A serial a 115200 baud informa as dimensões da tela na inicialização.

## Organização do código

[main.cpp](src/main.cpp) inicializa o Cardputer e atualiza a tela ativa a cada passagem pelo `loop()`. A abertura usa o tempo decorrido desde a inicialização e não bloqueia a atualização do dispositivo.

| Arquivo | Responsabilidade |
|---|---|
| [Tema.h](src/Tema.h) | Versão e cores compartilhadas |
| [SequenciaAbertura.h](include/SequenciaAbertura.h) | Tempos e etapas da abertura, com [testes sem placa](test/test_abertura/test_main.cpp) |
| [Abertura.cpp](src/Abertura.cpp) | Desenho do banner, inversão de cores e transição para a corrida |
| [Cachorro.cpp](src/Cachorro.cpp) | Desenho, movimento e liberação da memória da animação |
| [Menu.cpp](src/Menu.cpp) | Teclado, status, carrossel e tela de retorno |
| [Icones.h](src/Icones.h) | Contornos em pixel art de 16 × 16 |
| [MenuPrincipal.h](include/MenuPrincipal.h) | Categorias e ações sobre a [pilha de navegação](include/Navegacao.h) |

Consulte os [testes do menu](test/test_navegacao/test_main.cpp) e a [especificação](docs/especificacao.md) do escopo futuro.

Use português em nomes próprios do projeto, comentários e mensagens. Preserve os identificadores exigidos pelas bibliotecas e ferramentas.
