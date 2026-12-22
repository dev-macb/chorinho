# Chorinho

Firmware para o **M5Stack Cardputer v1.1**, com tela horizontal de 240 × 135 px.

Na versão `0.2.0-dev`, o banner e a animação do cachorro dão lugar ao menu horizontal. A categoria selecionada aparece maior no centro, entre as duas vizinhas. Os cinco marcadores indicam a posição no carrossel.

## Controles

| Tecla | Ação |
|---|---|
| `,` e `/` (setas esquerda e direita) | Percorrer Apps, Módulos, Ferramentas, Arquivo e Configurações, com retorno circular |
| `;` e `.` (cima e baixo) | Percorrer as opções do submenu |
| Enter | Abrir a categoria, confirmar a opção ou salvar o ajuste |
| Esc (tecla de crase) ou Backspace | Voltar ao menu principal mantendo a seleção |

O título da categoria ativa aparece em laranja no carrossel e à esquerda no cabeçalho do submenu, sem hora nem bateria. **Voltar** é sempre a primeira opção. As opções ainda indisponíveis mostram “Em desenvolvimento”. No menu principal, o cabeçalho mostra a hora centralizada e a barra de bateria à direita, sem porcentagem. A hora aparece como `--:--` até que o relógio seja ajustado. A sincronização ainda não foi implementada. Se a leitura de bateria for inválida, a barra fica vazia com contorno cinza.

## Arquivo → Cartão SD

Ao abrir, o Chorinho tenta montar o microSD sem formatar e mostra espaço total, usado e livre do sistema de arquivos em unidades decimais (1 GB = 1.000 MB). O cachorro gira durante a montagem e nas leituras que levam mais de 120 ms. Esc solicita a saída assim que a leitura terminar. A barra indica a porcentagem usada. Enter abre a raiz. Use cima e baixo para percorrer a lista em páginas de quatro linhas. As setas na lateral indicam páginas disponíveis. A lista usa os mesmos ícones de seleção e cores dos submenus e abrevia nomes longos com reticências. Enter abre pastas ou mostra o tamanho de um arquivo em bytes. As setas laterais percorrem nomes longos nos detalhes. Esc ou Backspace sobe um nível mantendo o foco. Saia do resumo para desmontar o cartão antes de removê-lo.

O explorador é somente leitura. O caminho da pasta admite até 32 níveis e 255 bytes incluindo o prefixo `/sd`. Se o cartão estiver ausente ou houver erro de leitura, verifique o encaixe e pressione Enter para tentar novamente. Esc retorna ao menu Arquivo.

## Arquivo → Interno

A tela mostra o espaço total, usado e livre do sistema de arquivos SPIFFS em unidades decimais (kB, MB, GB e TB) e a barra com o percentual usado. Enter atualiza os dados. Esc ou Backspace retorna a Arquivo. O cálculo exclui o firmware, a NVS e as demais áreas reservadas. A capacidade útil pode ser menor que a partição de 1,57 MB devido aos metadados do sistema de arquivos.

Se o SPIFFS não puder ser montado, a tela informa a capacidade da partição quando disponível e sinaliza a ausência de dados de uso. A consulta não formata a memória.

## Brilho da tela

Em **Configurações → Tela**, pressione Enter para abrir o ajuste. Use `,` e `/` para diminuir e aumentar o brilho em passos de 5 pontos percentuais (5% a 100%). A tela muda imediatamente. Enter salva na NVS e Esc ou Backspace restaura o valor anterior. O brilho salvo é aplicado antes do banner. O padrão é 80%.

Para verificar na placa, salve 40%, reinicie e confira o valor. Ajuste para 60%, cancele e confirme que o brilho voltou a 40%.

## Volume

Em **Configurações → Áudio**, pressione Enter. Use `,` e `/` para ajustar o volume de 0% a 100% em passos de 5 pontos percentuais. Cada mudança produz um bip curto, exceto em 0% (mudo). Enter salva na NVS. Esc ou Backspace cancela a prévia e restaura o volume anterior. O padrão é 30%.

Na placa, salve 20%, reinicie e confira o valor. Reduza até 0%, confirme o silêncio e cancele. O volume deve voltar a 20% sem alterar o brilho.

## Energia

Em **Configurações → Energia**, consulte a carga estimada e a tensão da bateria, atualizadas a cada cinco segundos. Se a leitura for inválida, a tela indica que a bateria está indisponível.

Use `,` e `/` para escolher entre Nunca (padrão), 15 s, 30 s, 1 min, 2 min, 5 min e 10 min. Enter grava o prazo na NVS. Esc ou Backspace descarta a alteração. A inatividade desliga apenas a iluminação da tela. O firmware continua funcionando.

Para testar, salve 15 s, reinicie e aguarde sem tocar no teclado. Pressione Enter e confira se a tela volta ao brilho anterior sem abrir nenhuma opção. Solte e pressione novamente para navegar.

## Conectividade

Em **Configurações → Conectividade**, use as setas verticais para escolher Wi-Fi ou Bluetooth e Enter para ligar ou desligar. Voltar e Esc retornam a Configurações. A tela indica o estado de cada rádio. Cada alteração é salva separadamente na NVS e aplicada no próximo boot. Ambos começam desligados.

O Wi-Fi funciona em modo estação. Bluetooth ativa o controlador BLE do ESP32-S3. Ligar um rádio não inicia conexão, anúncio, busca ou pareamento. Se a gravação falhar, o firmware tenta desfazer a mudança e exibe um aviso.

Para testar na placa, ligue apenas o Wi-Fi, reinicie e confira os dois estados. Repita apenas com Bluetooth e depois com ambos. Desligue os dois e verifique novamente após reiniciar.

## Sistema

Em **Configurações → Sistema**, escolha **Reiniciar** para manter as preferências ou **Restaurar padrões** para limpar as preferências do Chorinho e reiniciar com brilho de 80%, volume de 30% e tempo de inatividade em Nunca e ambos os rádios desligados. O cartão SD e os demais espaços da NVS são preservados.

A confirmação começa em **Cancelar**. Use a seta direita e Enter para executar. Esc ou Backspace cancela mesmo com a ação selecionada. Se a limpeza falhar, o dispositivo exibe um erro e não reinicia.

## Sobre

Em **Configurações → Sobre**, pressione Enter para consultar a versão do Chorinho, o modelo e a frequência da CPU, a RAM interna disponível para alocação (heap livre, total e mínimo livre desde a inicialização) e a capacidade da flash. Os valores são lidos ao abrir a tela. Enter, Esc ou Backspace retorna a Configurações com Sobre selecionado.

## Uso diário

No PowerShell, na raiz do projeto:

```powershell
.\chorinho.cmd testar
.\chorinho.cmd compilar
.\chorinho.cmd portas
```

- **testar** executa quatro testes simulados do backup, três da sequência de abertura, nove de brilho, volume, energia e conectividade e quinze de navegação e armazenamento.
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

A lógica independente do Cardputer fica em `include/core/` e é usada nos testes nativos. Em `src/ui/`, cada tela agrupa sua implementação e seus recursos. O tema é compartilhado entre as telas.

[main.cpp](src/main.cpp) inicializa o Cardputer e atualiza a tela ativa a cada passagem pelo `loop()`. A abertura usa o tempo decorrido desde a inicialização e não bloqueia a atualização do dispositivo.

| Arquivo | Responsabilidade |
|---|---|
| [Tema.h](src/ui/Tema.h) | Versão e cores compartilhadas |
| [SequenciaAbertura.h](include/core/SequenciaAbertura.h) | Tempos e etapas da abertura, com [testes sem placa](test/test_abertura/test_main.cpp) |
| [Abertura.cpp](src/ui/abertura/Abertura.cpp) | Desenho do banner, inversão de cores e transição para a corrida |
| [Cachorro.cpp](src/ui/abertura/Cachorro.cpp) | Desenho, movimento e liberação da memória da animação |
| [Menu.cpp](src/ui/menu/Menu.cpp) | Teclado, status, carrossel e navegação |
| [Submenus.cpp](src/ui/menu/Submenus.cpp) | Desenho das listas e telas de Configurações |
| [Texto.h](src/ui/menu/Texto.h) | Cabeçalhos, texto centralizado e dicas brancas na borda inferior |
| [Icones.h](src/ui/menu/Icones.h) | Ícones do carrossel e dos submenus |
| [MenuPrincipal.h](include/core/MenuPrincipal.h) | Categorias e ações sobre a [pilha de navegação](include/core/Navegacao.h) |

Consulte os [testes do menu](test/test_navegacao/test_main.cpp) e a [especificação](docs/especificacao.md) do escopo futuro.

Use português em nomes próprios do projeto, comentários e mensagens. Preserve os identificadores exigidos pelas bibliotecas e ferramentas.
