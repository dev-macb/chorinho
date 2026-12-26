# Desenvolvimento

- [Testes e validação](testes.md): suítes nativas e roteiro no aparelho.
- [Como contribuir com código](contribuir.md): passo a passo e convenções.
- [Recuperação](recuperacao.md): backup e restauração da flash.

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

Em uma instalação nova, compile antes de testar. A primeira compilação baixa as dependências e o esptool, usado pelos testes de backup.

## Comandos

| Comando | Resultado |
|---|---|
| `.\chorinho.cmd testar` | Testes dos scripts de backup e de métricas e suítes nativas |
| `.\chorinho.cmd compilar` | `.pio/build/cardputer/firmware.bin`, somente a aplicação |
| `.\chorinho.cmd medir` | `.pio/build/cardputer_metricas/firmware.bin`, com o [coletor de métricas](../interface/desempenho.md) |
| `.\chorinho.cmd portas` | Lista os dispositivos seriais |

Nenhum deles grava a placa. A verificação de camadas e seus testes são executados à parte:

```powershell
.\.venv\Scripts\python.exe scripts\verificar_camadas.py
```

```powershell
.\.venv\Scripts\python.exe -m unittest -b scripts.test_verificar_camadas
```

## Gravação na placa

Antes de gravar, faça o [backup da flash](recuperacao.md). Com autorização e a porta confirmada, use:

```powershell
$porta = Read-Host "Porta do Cardputer"
.\.venv\Scripts\pio.exe run -e cardputer -t upload --upload-port $porta
```

Se a porta não aparecer, use o modo de download descrito em [recuperação](recuperacao.md#capturar-a-flash-atual).
