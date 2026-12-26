# Desenvolvimento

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
| `.\chorinho.cmd medir` | `.pio/build/cardputer_metricas/firmware.bin`, com o [coletor de métricas](desempenho.md) |
| `.\chorinho.cmd portas` | Lista os dispositivos seriais |

Nenhum deles grava a placa. A verificação de camadas e seus testes são executados à parte:

```powershell
.\.venv\Scripts\python.exe scripts\verificar_camadas.py
```

```powershell
.\.venv\Scripts\python.exe -m unittest -b scripts.test_verificar_camadas
```

## Testes

As suítes nativas usam Unity e rodam no computador, no ambiente `native` do PlatformIO. Cobrem o `core`, o formato do perfil e o decodificador de MP3. Não comprovam o funcionamento do hardware.

| Suíte | Cobertura |
|---|---|
| `test_abertura` | Abertura, bloqueio, notificações e cenas |
| `test_ajustes` | Brilho, volume, inatividade, bateria, carga e rádios |
| `test_infravermelho` | Grade, formulário, emissor e quadros NEC |
| `test_navegacao` | Menus, explorador, cartão, áudio, gravador, teclado, diagnóstico, perfil, layout e métricas |
| `test_tempo` | Alarmes, soneca, contagens, Pomodoro e migração dos ajustes |

| Script em `scripts` | Função |
|---|---|
| `backup.py` | [Cópia e verificação da flash](recuperacao.md) |
| `metricas_ui.py` | [Resumo do desempenho da interface](desempenho.md) |
| `verificar_camadas.py` | Dependências entre camadas |

## Gravação na placa

Antes de gravar, confira o [backup e a recuperação](recuperacao.md). Com autorização e a porta confirmada, use:

```powershell
$porta = Read-Host "Porta do Cardputer"
.\.venv\Scripts\pio.exe run -e cardputer -t upload --upload-port $porta
```

Se a porta não aparecer, use o modo de download descrito em [recuperação](recuperacao.md#capturar-a-flash-atual).

## Conferência no aparelho

O roteiro completo está na [especificação](especificacao.md#validação-no-cardputer). Depois de uma gravação, confira ao menos:

1. **Boot.** Banner, animação e menu, sem cartão inserido. A serial informa a versão e as dimensões da tela.
2. **Navegação.** Passagem circular nos dois sentidos, acentos dos nomes e retorno de cada categoria com a seleção preservada.
3. **Brilho.** Sem USB, salve 40%, reinicie e confira. Ajuste para 60%, cancele e confirme a volta a 40%.
4. **Volume.** Salve 20%, reinicie e confira. Reduza até 0%, confirme o silêncio e cancele. O volume volta a 20% sem alterar o brilho.
5. **Rádios.** Ligue só o Wi-Fi, reinicie e confira os dois estados. Repita com o Bluetooth, com ambos e com nenhum.
6. **Interrupções.** Bloqueie durante áudio, gravação e teclado e confira a [tabela de efeitos](arquitetura.md#o-que-cada-interrupção-afeta).

## Como acrescentar uma funcionalidade

1. Escreva as regras em `include/core/<assunto>` e teste-as em `test`.
2. Coloque o acesso ao hardware em `src/services/<assunto>`. Falhas devem ter retorno e não podem impedir o boot.
3. Crie a tela em `src/ui/telas/<nome>`, conforme o [guia da interface](interface.md#como-acrescentar-uma-tela).
4. Ligue a tela em `src/app/Aplicacao.cpp`: abertura, `tratar`, `desenhar` e atualização em segundo plano.
5. Defina em `EventosGlobais.cpp` o que acontece no bloqueio.
6. Se usar o cartão, um canal de áudio ou um canal RMT, confira os [recursos compartilhados](arquitetura.md#recursos-compartilhados).
7. Execute os testes, a compilação e a verificação de camadas.
8. Atualize o [manual](manual.md), a [referência](referencia.md) e a situação do requisito na [especificação](especificacao.md#6-requisitos-funcionais-e-critérios-de-aceite).

## Convenções

- Use português em nomes próprios do projeto, comentários e mensagens. Preserve os identificadores exigidos pelas bibliotecas e ferramentas.
- Agrupe funções em namespaces. Evite herança e memória dinâmica quando uma função ou estrutura simples resolver.
- Guarde o tempo em `uint32_t` e compare por subtração, para suportar o estouro de `millis()`.
- Não espere em laço na interface. Operações longas do cartão usam `Cartao::executarEmSegundoPlano`.
- Comente o motivo de uma decisão, não o que a linha faz.
- Não registre segredos, códigos de pareamento ou texto digitado na serial.
