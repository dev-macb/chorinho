# Chorinho

Firmware de diagnóstico para o **M5Stack Cardputer v1.1**. A versão `0.1.1-dev` usa a tela horizontal de 240 × 135 px com o teclado abaixo do visor. Exibe a versão e conta eventos de teclado sem registrar as teclas digitadas. O menu ainda está em desenvolvimento.

## Uso diário

No PowerShell, na raiz do projeto:

```powershell
.\chorinho.cmd testar
.\chorinho.cmd compilar
.\chorinho.cmd portas
```

- **testar** executa quatro testes simulados do backup e três de navegação em C++.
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

A orientação horizontal foi confirmada no Cardputer v1.1 com a versão 0.1.1-dev. Após cada gravação, confira se “CHORINHO” aparece na horizontal e se o contador muda ao pressionar uma tecla. A serial a 115200 baud informa as dimensões da tela na inicialização.

## Código

- [Diagnóstico e tela](src/main.cpp)
- [Navegação](include/Navegacao.h) e [testes](test/test_navegacao/test_main.cpp)
- [Especificação do MVP](docs/especificacao.md)

Use português em nomes próprios do projeto, comentários e mensagens. Preserve os identificadores exigidos pelas bibliotecas e ferramentas.
