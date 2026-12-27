# Desenvolvimento

- [Testes e validação](testes.md): suítes nativas e roteiro no aparelho.
- [Desenvolver apps Lua](../apps/README.md): manifesto, API 1 e exemplo Ventura.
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

Em uma instalação nova, compile antes de testar. A primeira compilação baixa as dependências, incluindo o [Lua 5.4.8](../hardware/lua.md), e o esptool, usado pelos testes de backup.

## Comandos

Execute os comandos na raiz do repositório. O PlatformIO usa `src/` e `include/` para o firmware e `tests/native/` para as suítes C++. As ferramentas Python ficam em `tools/` e seus testes em `tests/python/`. A pasta `artifacts/` é reservada para saídas geradas e fica fora do Git.

| Comando | Resultado |
|---|---|
| `.\chorinho.cmd testar` | Testes Python em `tests/python/` e suítes nativas em `tests/native/` |
| `.\chorinho.cmd compilar` | `.pio/build/cardputer/firmware.bin`, somente a aplicação |
| `.\chorinho.cmd medir` | `.pio/build/cardputer_metricas/firmware.bin`, com o [coletor de métricas](../interface/desempenho.md) |
| `.\chorinho.cmd portas` | Lista os dispositivos seriais |

Nenhum deles grava a placa. Para verificar as dependências entre camadas no código atual, execute:

```powershell
.\.venv\Scripts\python.exe tools\verificar_camadas.py
```

## GitHub Actions

O [workflow Firmware](../../.github/workflows/firmware.yml) roda em pull requests, em pushes para `main` e `dev`, no envio de uma tag de versão e por acionamento manual. Ele verifica as camadas, compila o ambiente `cardputer` e roda os testes Python e nativos. Em uma execução bem-sucedida, abra **Artifacts**, baixe `chorinho-cardputer-<sha>` e extraia o `firmware.bin` da aplicação.

O ZIP contém somente a imagem da aplicação. A gravação desse binário pressupõe que a placa já tenha o bootloader e a tabela de partições compatíveis. O resultado da primeira gravação pelo artefato está no [plano de refatoração](../projeto/refatoracao.md#resultado-da-etapa-6).

### Publicar uma versão

Envie uma tag no formato `vMAJOR.MINOR.PATCH` para publicar o `firmware.bin` em [GitHub Releases](https://github.com/dev-macb/chorinho/releases). O job de publicação usa o mesmo binário da execução de CI, depois que todas as verificações passam. Um sufixo como `-rc.1` ou `-dev` marca a versão como pré-release.

O build de uma tag usa o nome dela sem o prefixo `v` na abertura, na tela **Sobre** e no log serial. Por exemplo, `v0.2.0-rc.1` aparece como `0.2.0-rc.1`. As compilações sem tag usam `0.2.0-dev`.

Por exemplo, em um commit já revisado:

```powershell
git tag -a v0.2.0-rc.1 -m "Chorinho v0.2.0-rc.1"
git push origin v0.2.0-rc.1
```

## Gravação na placa

Antes de gravar, faça o [backup da flash](recuperacao.md). Com autorização e a porta confirmada, use:

```powershell
$porta = Read-Host "Porta do Cardputer"
.\.venv\Scripts\pio.exe run -e cardputer -t upload --upload-port $porta
```

Se a porta não aparecer, use o modo de download descrito em [recuperação](recuperacao.md#capturar-a-flash-atual).
