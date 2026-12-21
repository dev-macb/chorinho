# Chorinho

Firmware de diagnóstico para o **M5Stack Cardputer v1.1**, com tela horizontal de 240 × 135 px.

Na abertura, **CHORINHO** ocupa a largura da tela, com a versão `0.1.6-dev` centralizada a 2 pixels da borda inferior. As cores se invertem uma vez por 130 ms. Em seguida, o cachorro de contorno azul pixelado corre atrás do próprio rabo por duas voltas de 1,1 segundo cada. A leitura do teclado começa após a abertura. O contador registra eventos sem armazenar as teclas digitadas.

## Uso diário

No PowerShell, na raiz do projeto:

```powershell
.\chorinho.cmd testar
.\chorinho.cmd compilar
.\chorinho.cmd portas
```

- **testar** executa quatro testes simulados do backup, três da sequência de abertura e três de navegação.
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

A orientação horizontal foi confirmada no Cardputer v1.1 com a versão 0.1.1-dev. Após gravar a nova versão, confira se as oito letras aparecem inteiras, se as cores invertem uma única vez e se o cachorro completa duas voltas antes de dar lugar ao contador. Pressione uma tecla e confira se o contador avança. A serial a 115200 baud informa as dimensões da tela na inicialização.

## Organização do código

[main.cpp](src/main.cpp) inicializa o Cardputer e atualiza a tela ativa a cada passagem pelo `loop()`. A abertura usa o tempo decorrido desde a inicialização e não bloqueia a atualização do dispositivo.

| Arquivo | Responsabilidade |
|---|---|
| [Tema.h](src/Tema.h) | Versão e cores compartilhadas |
| [SequenciaAbertura.h](include/SequenciaAbertura.h) | Tempos e etapas da abertura, com [testes sem placa](test/test_abertura/test_main.cpp) |
| [Abertura.cpp](src/Abertura.cpp) | Desenho do banner, inversão de cores e transição para a corrida |
| [Cachorro.cpp](src/Cachorro.cpp) | Desenho, movimento e liberação da memória da animação |
| [Contador.cpp](src/Contador.cpp) | Leitura do teclado e atualização do contador |

Quando o menu estiver pronto, substitua em `main.cpp` a inclusão de `Contador.h` e as chamadas a `Contador::iniciar()` e `Contador::atualizar()`. A abertura independe da tela seguinte. A [navegação](include/Navegacao.h) permanece isolada e [testada](test/test_navegacao/test_main.cpp), sem integração ao firmware atual. Consulte a [especificação](docs/especificacao.md) para o escopo futuro.

Use português em nomes próprios do projeto, comentários e mensagens. Preserve os identificadores exigidos pelas bibliotecas e ferramentas.
