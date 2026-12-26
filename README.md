# Chorinho

Firmware para o **M5Stack Cardputer v1.1**, com tela horizontal de 240 × 135 px.

Na versão `0.2.0-dev`, após o banner e a animação do cachorro, o aparelho abre o menu horizontal por padrão. Pressione G0 para alternar entre o menu e a tela de bloqueio. A categoria selecionada aparece maior no centro, entre as duas vizinhas. Os cinco marcadores indicam a posição no carrossel.

## Controles

| Tecla | Ação |
|---|---|
| `,` e `/` (setas esquerda e direita) | Percorrer Apps, Módulos, Ferramentas, Arquivo e Configurações, com retorno circular |
| `;` e `.` (cima e baixo) | Percorrer as opções do submenu |
| `1` a `5` | Abrir Apps, Módulos, Ferramentas, Arquivo ou Configurações diretamente no menu principal |
| G0 | Mostrar o disfarce ou voltar à tela anterior |
| Enter | Abrir a categoria, confirmar a opção ou salvar o ajuste |
| Esc (tecla de crase) ou Backspace | Voltar um nível mantendo a seleção |

O título da categoria ativa aparece em laranja no carrossel e à esquerda no cabeçalho do submenu, sem hora nem bateria. **Voltar** é sempre a primeira opção. Quando o texto do item selecionado ultrapassa o espaço disponível, ele desliza com pausas no início e no fim. O ícone e o valor ficam fixos. As opções ainda indisponíveis mostram “Em desenvolvimento”. No menu principal, o cabeçalho mostra a hora centralizada e a barra de bateria à direita, sem porcentagem. A hora aparece como `--:--` até que o relógio seja ajustado. Ajuste a hora em **Configurações → Data e Hora**. Quando o nível da bateria está indisponível, a barra mostra um traço cinza. Com USB de dados conectado ou carga detectada, o ícone USB aparece em azul na pilha à esquerda da hora, também na tela de bloqueio. No cabeçalho do Teclado USB, o ícone fica laranja quando a sessão está ativa.

## Data e Hora

Em **Configurações → Data e Hora**, use esquerda e direita para selecionar hora, minuto, dia, mês ou ano. Cima e baixo alteram o campo em azul. Enter aplica a hora local no formato de 24 horas e zera os segundos. Esc cancela.

O menu e o disfarce usam o relógio do sistema. Sem hora válida, o editor começa à meia-noite da data de compilação. Após perda de alimentação, confira a hora e reajuste se necessário. Não há sincronização automática pela rede.

## Disfarce

Nos menus, pressione G0 para mostrar o Chorinho em seu quintal, como em um bichinho virtual. As cenas indicam o que está ativo no aparelho:

| Notificação | Cena | Objeto em laranja |
| --- | --- | --- |
| Cartão SD montado | Rói o osso. Durante uma operação, cava | Osso |
| Contagem, soneca ou alarme ligado | Corre atrás da bolinha | Bolinha |
| Bluetooth ligado | Brinca com um passarinho | Passarinho |
| Wi-Fi ligado | Senta e levanta as orelhas para a antena | Antena |
| Bateria baixa | Deita ao lado do pote vazio | Pote |
| Indício de carga ou carga confirmada | Come e abana o rabo | Ração |

Cada cena dura pelo menos dez segundos e só troca ao terminar o movimento. Uma notificação nova é a próxima a aparecer. A bateria baixa volta a cada duas cenas. Sem notificações, o cachorro passeia, fareja e cochila. O aviso de bateria baixa aparece em 15% e some em 20% ou quando o driver confirma a carga.

No cabeçalho, os ícones de SD, relógio, Bluetooth e Wi-Fi ficam à esquerda da hora, com o item em cena em laranja. O cabeçalho mostra a barra de bateria verde quando há USB de dados, indício de carga ou carga confirmada. Fora da indicação de carga, o aviso de bateria baixa aparece no contorno vermelho. O cartão conta como conectado enquanto está montado, por exemplo com o explorador aberto.

A opção **Apagar tela após** também vale no disfarce. Com a tela apagada, qualquer tecla ou G0 apenas reacende a iluminação e mantém o bloqueio. Com a tela acesa, pressione G0 para retomar a seleção ou o ajuste em andamento. O teclado fica bloqueado, exceto para responder aos avisos do Relógio. O disfarce não exige senha.

## Módulos e Ferramentas

**Módulos** (tecla 2) reúne Wi-Fi, Bluetooth, infravermelho, USB, GPIO / Expansão e periféricos externos.

**Ferramentas** (tecla 3) reúne Relógio, Reprodutor de áudio, Gravador e Diagnóstico. A partir de Voltar, pressione cima para ir direto ao Diagnóstico.

### Módulos → Infravermelho

Abra **TV**, **Som**, **Ar-condicionado** ou **Enviar código**. As três grades permitem percorrer os botões com as setas. Os comandos das grades aparecem em cinza enquanto faltarem perfis de aparelhos. A temperatura inicial de 16 °C é uma indicação da grade e ficará ajustável com um perfil.

Em **Enviar código**, use ↑ e ↓ para escolher o campo. Em **Protocolo**, use ◀ e ▶ para alternar entre NEC e NEC estendido. Digite o endereço e o comando pelo teclado físico. Backspace apaga o último caractere no campo. O endereço aceita até dois dígitos em NEC e até quatro em NEC estendido. O comando aceita até dois em ambos. O prefixo `0x` é opcional. Os valores inválidos ficam em vermelho.

Enter abre a confirmação com **Cancelar** selecionado. Confira o endereço, o comando e o protocolo. Use ▶ para selecionar **Transmitir** e pressione Enter. Esc volta da confirmação ou interrompe uma transmissão ainda em curso.

O cabeçalho informa a disponibilidade do periférico e o resultado do envio. **Enviado** significa que o RMT concluiu a emissão de um quadro. A resposta só pode ser confirmada no aparelho de destino. O módulo funciona localmente, apenas em transmissão, com um quadro por envio. O Cardputer v1.1 tem emissor IR no GPIO44 e não tem receptor para captura ou aprendizagem. A validação física está pendente no checklist da seção 10. [Pinagem do Cardputer v1.1](https://docs.m5stack.com/en/core/Cardputer_v1.1) · [API interna de IR](docs/interface.md#infravermelho) · [Checklist](docs/especificacao.md#validação-no-cardputer)

### Módulos → Bluetooth → Enumerar

O cachorro gira durante a busca passiva de cinco segundos. A tela lista até 32 dispositivos anunciantes por intensidade do sinal (RSSI), do maior para o menor. Quando o anúncio não inclui um nome, aparece o endereço anunciado.

Use cima e baixo para percorrer a lista e Enter para ver nome, endereço e sinal. **Nova busca** substitui a lista. Esc volta ou cancela a busca em andamento. Uma busca já iniciada pode terminar durante o bloqueio, e o resultado fica disponível ao voltar. O rádio retorna ao estado anterior após a busca. A tela consulta apenas os dados de anúncio e não conecta nem pareia.

### Teclados e simulação

**Módulos → Bluetooth → Teclado** permite digitar pelo teclado físico do Cardputer em um computador ou celular com suporte a teclado BLE. Abra a opção e procure **Chorinho** em **Parear novo dispositivo** nas configurações Bluetooth do Android. Siga o que aparece no Cardputer:

- **Compare os códigos.** Se os seis dígitos coincidirem, pressione **Enter** no Cardputer e confirme também no Android. Se forem diferentes, pressione **Backspace** para recusar.
- **Digite o código aqui.** Digite no Cardputer os seis dígitos que aparecem no outro dispositivo e pressione **Enter**. **Backspace** apaga o último dígito.
- **Código de pareamento.** Digite no outro dispositivo os seis dígitos que aparecem no Cardputer.

O cachorro gira durante a inicialização e as esperas de conexão. Solte as teclas e aguarde **Teclado ativo**.

Se o outro dispositivo já tiver um pareamento do firmware anterior, remova **Chorinho** das configurações Bluetooth dele antes de parear de novo. Em caso de falha, a tela indica a etapa e a serial a 115200 baud registra eventos com o prefixo `BLE:`. Para verificar a reconexão, saia com Fn + Backspace, abra o teclado novamente e confirme se o outro dispositivo volta a receber teclas.

Use Fn com as setas para navegar, Fn com a tecla de crase para enviar Esc e **Fn + Backspace** para sair. O bloqueio e os avisos do relógio pausam o envio de teclas, preservam uma conexão pronta e encerram tentativas de pareamento em andamento. Ao voltar, solte as teclas para retomar a digitação. Se o outro dispositivo se desconectar durante a pausa, o Chorinho volta a anunciar o teclado quando a tela do teclado reaparecer. Ao sair, o firmware restaura o estado anterior do rádio e mantém a preferência salva em Conectividade.

**Módulos → USB → Transferências** compartilha o microSD inteiro pelo cabo USB de dados. Abra a unidade no Explorador do Windows ou no gerenciador de arquivos do Linux. Você pode copiar arquivos nos dois sentidos e escolher qualquer pasta do cartão, como `/scripts` ou `/audio`.

Ao terminar, ejete a unidade no computador antes de desconectar o cabo. Se o sistema oferecer apenas a opção de desmontar, desmonte todos os volumes do cartão e use **Esc → Enter** no Cardputer para encerrar. O firmware libera o cartão para uso local ao encerrar a sessão.

**Módulos → USB → Teclado** permite digitar no computador usando o teclado físico do Cardputer. Use um cabo USB de dados, abra a opção e solte as teclas. O computador determina o layout de digitação. Use Fn com as setas para navegar, Fn com a tecla de crase para enviar Esc e Fn + Backspace para sair. O bloqueio e os avisos do relógio encerram o modo teclado.

O dispositivo apresenta as interfaces de teclado HID, serial CDC e armazenamento MSC desde a inicialização. O microSD fica disponível ao computador durante **Transferências**. A porta COM pode mudar após a atualização. As teclas físicas só são transmitidas pelo cabo com o modo Teclado USB aberto.

**Módulos → USB → BadUSB** e **Módulos → Bluetooth → BadBLE** abrem a mesma simulação visual local. Em `/scripts` na raiz do SD, coloque arquivos de texto UTF-8 com extensão `.txt`, `.duck` ou `.ducky`. Selecione um arquivo com as setas e pressione Enter para ver a prévia. Use as setas para mudar de página. No BadBLE, o cachorro gira durante a montagem e as leituras do cartão.

Enter inicia o destaque desde o começo, uma linha de tela a cada 900 ms, até o limite de 256 páginas. O LED fica vermelho durante a simulação. Enter ou Esc interrompe e mantém a página atual. Na prévia, Esc volta à lista. A simulação apenas exibe o texto na tela do Cardputer.

**SpamBLE** aparece como **Em desenvolvimento** no menu Bluetooth.

## Ferramentas → Reprodutor de áudio

Coloque as faixas diretamente em `/audio` ou organize-as em subpastas por artista ou álbum. Para mover arquivos existentes, use **Arquivo → Cartão SD**.

Pressione `3`, abra **Reprodutor de áudio** e navegue com as setas e Enter. Na pasta `/audio`, Esc retorna a Ferramentas. A lista mostra pastas e arquivos `.mp3` e `.wav`. O reprodutor aceita MP3 e WAV PCM sem compressão (8 ou 16 bits, 8 a 48 kHz), mono ou estéreo.

O áudio é lido em blocos. Quando o MP3 não informa a duração, a tela mostra o tempo decorrido e a barra acompanha a posição no arquivo. A decodificação usa [dr_mp3](https://github.com/mackron/dr_libs/blob/dfbebc36e7a17a0f9511798c1bd77d96f0e74413/dr_mp3.h), incluído no projeto com a licença original.

- **Enter** inicia a faixa selecionada, pausa ou retoma. Ao terminar, Enter toca novamente.
- **Esc** para e volta à lista com a faixa selecionada.
- O volume segue **Configurações → Tela e Notificação → Áudio**. Bloquear a tela ou receber um alarme pausa a faixa. Use Enter para retomar.

## Ferramentas → Gravador

Ao abrir o gravador, o microfone mostra o espectro de frequências ao vivo, dos graves à esquerda aos agudos à direita. A prévia não grava no cartão.

- **Enter** inicia a gravação. Pressione novamente para pausar ou retomar.
- **Esc** encerra e salva a gravação, inclusive em pausa. Na prévia, Esc volta a Ferramentas.
- Depois de salvar, **Enter** abre uma nova prévia e **Esc** volta a Ferramentas.
- O bloqueio de tela e os avisos do relógio encerram a captura e salvam a gravação em andamento.

As gravações ficam em `/audio/REC_XXXXXXXX.wav` no cartão SD. O gravador cria a pasta se necessário. Cada minuto de áudio PCM mono de 16 bits a 16 kHz ocupa cerca de 1,92 MB. Para ouvir, abra **Ferramentas → Reprodutor de áudio**.

## Ferramentas → Relógio

Um relógio azul aparece à esquerda no cabeçalho do menu principal e do disfarce quando há uma contagem em andamento, uma soneca pendente ou um alarme ligado com hora válida. Contagens pausadas não ativam o ícone.

Abra a ferramenta pelo menu **Ferramentas → Relógio**. Use as setas verticais para selecionar uma função e Enter para abrir. Esc volta sem interromper contagens em andamento.

- **Alarmes** — a lista mostra Voltar e os três horários semanais na mesma tela. Selecione um alarme e use esquerda/direita para escolher o estado, a hora, os minutos ou um dia. Cima/baixo altera o valor. Ative o alarme, deixe em verde os dias desejados e salve com Enter. Esc descarta as alterações. Ao tocar, Enter adia por cinco minutos e Esc encerra o aviso.
- **Cronômetro** — Enter inicia, pausa ou retoma. **Z** para e zera a contagem em qualquer momento.
- **Temporizador** — escolha horas, minutos ou segundos com esquerda/direita e ajuste com cima/baixo. Enter inicia, pausa ou retoma. **Z** interrompe a contagem e volta a 00:00:00. Ao terminar, Enter ou Esc fecha o aviso.
- **Pomodoro** — Enter inicia, pausa manualmente ou retoma uma sessão de foco. A duração padrão é 20 minutos. Antes de iniciar, pressione **C** para escolher de 1 a 90 minutos com as setas e salve com Enter. **R** restaura a duração configurada e deixa a contagem parada até pressionar Enter. Ao terminar, o aparelho emite um aviso e aguarda uma nova sessão, sem intervalos automáticos.

Se a data ou a hora do sistema for inválida, o cabeçalho mostra **Sem hora**. Ainda é possível editar alarmes, mas eles só disparam após o ajuste em **Configurações → Data e Hora**. A validação é local e não confere a hora com uma fonte externa. Cronômetro, temporizador e Pomodoro continuam disponíveis.

O volume configurado vale para todos os avisos, inclusive o silêncio. Com a tela em repouso por inatividade, um aviso acende o painel. Durante o uso do microfone do gravador, o aviso é visual para preservar a captura. No disfarce, o aviso aparece sobre a animação. Enquanto o aviso está ativo, G0 não desbloqueia o aparelho. Ao encerrar ou adiar, o cachorro reaparece e o menu permanece bloqueado. O aviso do Pomodoro fecha após cinco segundos em tela.

Os alarmes e ajustes do Pomodoro ficam na NVS local, fora do perfil JSON do SD. Restaurar padrões apaga esses ajustes. As contagens, sessões e sonecas duram até reiniciar. O aparelho precisa permanecer ligado para emitir os avisos.

## Ferramentas → Diagnóstico

Pressione **3** e selecione **Diagnóstico**. O painel reúne seis componentes, com nível e tensão da bateria no cabeçalho quando a medição é válida. Use as quatro setas para mudar o foco e Enter para testar. Esc volta ao painel ou sai para Ferramentas. Os testes não alteram as preferências.

| Componente | Leitura e teste |
|---|---|
| Teclado | Enter inicia uma nova contagem. Solte Enter e pressione as teclas. Laranja indica tecla pressionada e verde indica tecla já detectada. Esc sai e fica fora da contagem de 55 teclas. O total fica visível no painel. |
| Tela | Resolução e brilho. Enter abre as barras de cor e escala de cinza. As setas laterais percorrem vermelho, verde, azul, branco, preto e uma grade de contraste. Esc sai mesmo na tela preta. |
| Áudio | Volume e disponibilidade do microfone segundo o driver, sem gravação. Enter solicita um tom atenuado de 880 Hz por 180 ms. O volume zero é respeitado. Confira o som pelo ouvido. |
| Bateria | Mostra a indicação de carga disponível. |
| Rádios | Mostra os rádios ligados. Enter atualiza sem alterar o Wi-Fi ou Bluetooth LE. |
| Memória e SD | Percentuais usados no SPIFFS e no cartão. A consulta começa ao abrir o painel e pode ser repetida com Enter. O teste monta o cartão, lê a raiz e desmonta sem gravar ou formatar. Aguarde a conclusão para sair ou remover o cartão. Dois traços indicam leitura indisponível. |

## Arquivo → Cartão SD

Ao abrir, o Chorinho tenta montar o microSD sem formatar e mostra espaço total, usado e livre do sistema de arquivos em unidades decimais (1 GB = 1.000 MB). O cachorro gira por pelo menos um segundo na montagem e nas novas tentativas. Nas pastas, a animação aparece se a leitura passar de 120 ms. Esc solicita a saída assim que a leitura terminar. A barra indica a porcentagem usada. Enter abre a raiz. Após Voltar, aparecem as pastas em ordem alfabética e depois os arquivos, também em ordem alfabética, com fonte regular. O explorador relê o diretório a cada troca de página para manter o consumo de memória limitado. Use cima e baixo para percorrer a lista em páginas de quatro linhas. As setas na lateral indicam páginas disponíveis. A lista usa os mesmos ícones de seleção e cores dos submenus e abrevia nomes longos com reticências. Enter abre pastas ou mostra os detalhes do arquivo. A tela apresenta extensão, tamanho decimal, bytes, última modificação registrada no cartão e pasta. A data depende do relógio que gravou o arquivo. As setas laterais percorrem nomes longos nos detalhes. Esc ou Backspace sobe um nível mantendo o foco. Saia do resumo para desmontar o cartão antes de removê-lo.

Para formatar, acesse **Configurações → Armazenamento → Formatar cartão SD**.

A navegação não altera os arquivos. O caminho da pasta admite até 32 níveis e 255 bytes incluindo o prefixo `/sd`. Se o cartão estiver ausente ou houver erro de leitura, verifique o encaixe e pressione Enter para tentar novamente. Esc retorna ao menu Arquivo.

### Ações do explorador

Na lista do cartão, pressione **A** para abrir **Ações**. **Nova pasta** cria uma pasta no diretório aberto, inclusive quando a seleção está em Voltar. **Renomear** aparece com um arquivo ou pasta selecionado. Em arquivos, o cursor começa antes da extensão. Para **Copiar** ou **Mover**, selecione um arquivo e escolha a ação. Abra a pasta de destino e use **A → Colar**, inclusive sobre Voltar. O destino é sempre a pasta aberta. X limpa a seleção pendente. A transferência é de um arquivo por vez, dentro do cartão SD.

Se o nome já existir, informe outro nome ou pressione Esc para voltar. O destino existente é preservado. Na cópia, a barra acompanha os bytes transferidos. Esc interrompe a cópia e o firmware tenta remover o arquivo parcial. Para mover, a barra indica o prazo de um segundo para cancelar antes da troca de caminho no cartão. Após a conclusão, o foco passa para o arquivo no destino. Não remova o cartão durante a transferência.

Digite o nome e use Backspace para apagar. Fn com esquerda ou direita move o cursor. Fn com cima ou baixo vai ao início ou fim. Enter salva e volta à lista. Esc cancela a edição e retorna às ações. O explorador recusa nomes inválidos ou já existentes. Não remova o cartão durante a gravação.

**Excluir** remove um arquivo ou uma pasta vazia. Confira o nome na confirmação. Nomes longos deslizam na tela. A seleção começa em **Cancelar**. Use a seta direita e Enter para confirmar no botão vermelho **Excluir**. Esc volta às ações. A exclusão é permanente. Pastas com conteúdo são preservadas.

### Prévia de arquivos

Pressione Enter no arquivo para ver nome e tamanho. Pressione Enter novamente para abrir a prévia quando disponível. Esc ou Backspace retorna aos detalhes e depois à lista. A prévia é somente leitura.

- **Texto UTF-8** — TXT, Markdown, LOG, CSV, TSV, JSON, XML, HTML, CSS, INI, CFG, CONF, YAML, TOML, SVG e código C/C++, Arduino, Python, JS, TS, Lua, Shell e SQL. A tela mostra o texto original sem executar código ou renderizar marcação. Use as setas para avançar ou voltar. A prévia exibe até 256 páginas de sete linhas, com quebra automática. A fonte limita os caracteres visíveis.
- **Imagens** — JPG/JPEG, PNG e BMP de até 2 MiB, conforme suporte do M5GFX e memória disponível. A imagem é ajustada à área de 224 × 96 pixels. BMP aceita até 1.024 × 2.048 pixels.
- **Demais formatos** — nome e tamanho sem prévia.

## Arquivo → Interno

A tela mostra o espaço total, usado e livre do sistema de arquivos SPIFFS em unidades decimais (kB, MB, GB e TB) e a barra com o percentual usado. Enter atualiza os dados. Esc ou Backspace retorna a Arquivo. O cálculo exclui o firmware, a NVS e as demais áreas reservadas. A capacidade útil pode ser menor que a partição de 1,57 MB devido aos metadados do sistema de arquivos.

Se o SPIFFS não puder ser montado, a tela informa a capacidade da partição quando disponível e sinaliza a ausência de dados de uso. A consulta não formata a memória.

## Tela e Notificação

Em **Configurações → Tela e Notificação**, use cima e baixo para selecionar a opção e as setas laterais para alterar o valor. Enter em um dos ajustes salva as quatro opções. Esc, Backspace ou Voltar descartam as alterações.

- **Brilho** varia de 5% a 100% em passos de 5 pontos percentuais, com prévia imediata. O padrão é 80%.
- **Áudio** ajusta o volume de 0% a 100% em passos de 5 pontos percentuais. Cada mudança produz um bip curto, exceto em 0% (mudo). O padrão é 30%.
- **Apagar tela após** permite escolher Nunca (padrão), 15 s, 30 s, 1 min, 2 min, 5 min ou 10 min. A inatividade coloca o painel em repouso, apaga a iluminação e suspende o desenho. Áudio, gravação, operações no SD, conexões HID, busca BLE, transmissão IR e simulação continuam em segundo plano. A primeira tecla reacende a tela sem executar ações nem enviar um relatório HID com essa tecla.
- **Iniciar na tela de bloqueio** começa em Não. Escolha Sim para abrir a tela de bloqueio após a animação. G0 continua disponível nos dois modos.

Para verificar na placa, salve 40%, reinicie e confira o valor. Ajuste para 60%, cancele e confirme que o brilho voltou a 40%.

Na placa, salve 20%, reinicie e confira o valor. Reduza até 0%, confirme o silêncio e cancele. O volume deve voltar a 20% sem alterar o brilho.

## Energia

Em **Configurações → Energia → Reiniciar**, confirme o reinício com a seta direita e Enter. A opção inicial é Cancelar. As preferências são mantidas.

Em **Configurações → Energia → Consultar Bateria**, a tensão em mV e o percentual estimado, marcado com `~`, vêm da mesma leitura. O firmware amostra o ADC nativo uma vez por segundo e usa a mediana de três leituras para reduzir oscilações. A tela atualiza os números a cada cinco segundos. Após três amostras inválidas seguidas, indica bateria indisponível.

**USB ativo** indica comunicação de dados com o computador. Durante o USB de dados ou uma indicação de carga, a consulta exibe a tensão e oculta o percentual. O percentual volta após dez segundos sem esses sinais, para aguardar a estabilização da leitura. **Indício de carga** aparece se a tensão filtrada subir 30 mV entre médias de cinco amostras. Uma queda de 25 mV a partir do pico ou cerca de 90 segundos sem alta relevante limpam o indício. Após mudanças na iluminação ou na atividade dos periféricos acompanhados, o firmware preserva um indício ativo e estabelece uma nova referência de tensão após a estabilização. No Cardputer v1.1, variações no consumo podem parecer carga e uma carga lenta pode passar despercebida. A barra verde, o ícone USB e o LED verde indicam alimentação detectada por USB de dados ou por indicação de carga. A alimentação que ele compartilha com a luz de fundo fica em potência máxima nesse período, inclusive com o painel em repouso. Quando a indicação termina, o firmware restaura o brilho configurado ou desliga a iluminação se o painel continuar em repouso. [Medição no Cardputer v1.1](https://docs.m5stack.com/en/core/Cardputer_v1.1)

## Conectividade

Em **Configurações → Conectividade**, use as setas verticais para escolher Wi-Fi ou Bluetooth e Enter para ligar ou desligar. Voltar e Esc retornam a Configurações. A tela indica o estado de cada rádio. A mudança vale na hora e é salva na NVS para ser reaplicada nos próximos boots. Ambos começam desligados.

O Wi-Fi funciona em modo estação. Bluetooth ativa o controlador BLE do ESP32-S3. Ligar um rádio não inicia conexão, anúncio, busca ou pareamento. Se a gravação falhar, o firmware tenta desfazer a mudança e exibe um aviso.

Para testar na placa, ligue apenas o Wi-Fi, reinicie e confira os dois estados. Repita apenas com Bluetooth e depois com ambos. Desligue os dois e verifique novamente após reiniciar.

## Armazenamento

Em **Configurações → Armazenamento → Formatar cartão SD**, o firmware verifica a leitura do cartão e abre a confirmação com **Cancelar** selecionado. Esc ou Enter em Cancelar retorna a Armazenamento. Seta direita e Enter em **Formatar** apagam todos os dados e recriam o volume FAT/FAT32. Faça backup antes. Não remova o cartão nem desligue o aparelho durante a operação.

Abra **Configurações → Armazenamento → Restaurar padrões** para limpar as preferências do Chorinho, inclusive os alarmes e a duração do Pomodoro, e reiniciar com brilho de 80%, volume de 30%, tempo de inatividade em Nunca, início no menu e ambos os rádios desligados. O cartão SD e os demais espaços da NVS são preservados.

A confirmação começa em **Cancelar**. Use a seta direita e Enter para executar. Esc ou Backspace cancela mesmo com a ação selecionada. Se a limpeza falhar, o dispositivo exibe um erro e não reinicia.

### Configurações no cartão SD

Em **Configurações → Armazenamento**, use **Salvar no SD** para exportar o perfil atual para `/chorinho.json`. A confirmação avisa que o arquivo existente será substituído. Antes de gravar o perfil, o firmware cria as pastas `/audio` e `/scripts` que faltarem na raiz do cartão. O conteúdo das pastas existentes é preservado. Se algum desses nomes já pertencer a um arquivo, o salvamento é interrompido e a tela indica qual caminho verificar. Use **Ler do SD** para validar o perfil, gravá-lo na NVS e reiniciar. A seleção inicial é Cancelar nas duas ações. Escolha a ação à direita e pressione Enter para confirmar.

O [exemplo de fábrica](docs/chorinho.json) pode ser copiado para a raiz do cartão. A inicialização normal usa a NVS e independe do cartão. O firmware lê as chaves das versões anteriores até salvar o novo perfil. Restaurar padrões também redefine os extras e preserva o arquivo do cartão.

O JSON aceita até 2.048 bytes em UTF-8, versão 1, cinco campos obrigatórios e um opcional em `padroes` e um objeto `extras` opcional. Use números inteiros e booleanos JSON.

| Campo | Valores |
|---|---|
| `brilho`, `volume` | Múltiplos de 5 até 100, mínimos de 5 e 0 respectivamente |
| `iniciarBloqueado` | Opcional, `false` por padrão e `true` para iniciar no bloqueio |
| `inatividade` | 0, 15, 30, 60, 120, 300 ou 600 segundos |
| `wifi`, `ble` | `true` ou `false` |
| `extras.leituraMs` | Tempo mínimo da montagem do SD de 0 a 5.000 ms |
| `extras.tomHz` | Frequência da prévia sonora de 100 a 2.000 Hz |
| `extras.passoMs` | Tempo por pixel dos textos deslizantes dos submenus e do SD de 10 a 200 ms |

Os extras omitidos usam os valores de fábrica. Outras chaves dentro de `extras` são preservadas sem execução. A profundidade máxima é de cinco níveis. O perfil normalizado também deve caber em 2.048 bytes. Evite incluir segredos pois o arquivo contém texto simples.

O firmware verifica a escrita em `chorinho.tmp` antes de substituir o arquivo anterior. Se houver interrupção e aparecer um aviso de recuperação, confira `chorinho.json`, `chorinho.tmp` e `chorinho.bak` em um computador. Preserve a cópia válida e mova os auxiliares para fora da raiz antes de exportar de novo.

## Sobre

Em **Configurações → Sobre**, pressione Enter para consultar a versão do Chorinho, o modelo e a frequência da CPU, a RAM interna disponível para alocação (heap livre, total e mínimo livre desde a inicialização) e a capacidade da flash. Os valores são lidos ao abrir a tela. Enter, Esc ou Backspace retorna a Configurações com Sobre selecionado.

## Uso diário

No PowerShell, na raiz do projeto:

```powershell
.\chorinho.cmd testar
.\chorinho.cmd compilar
.\chorinho.cmd medir
.\chorinho.cmd portas
```

- **testar** verifica o backup, o relatório de desempenho e as suítes nativas de abertura, ajustes, navegação e tempo.
- **medir** gera a [variante com métricas da interface](docs/desempenho.md) em `.pio/build/cardputer_metricas/firmware.bin`. A coleta fica desativada na compilação normal.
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

Após reiniciar, confira o banner e a animação. Se o bloqueio estiver ativo, pressione G0. Confira os cinco ícones do menu. Verifique os acentos dos nomes, a barra de status e a passagem circular nos dois sentidos. Abra cada categoria e confirme que **Voltar** restaura a seleção. A serial a 115200 baud informa as dimensões da tela na inicialização.

## Organização do código

Os arquivos de `include/config/` definem o perfil, o formato JSON e a identificação do firmware. Em `src/config/` ficam a gravação do perfil na NVS e a transferência dele para o SD. O acesso ao hardware fica em `src/services/`, incluindo os alarmes e a duração do Pomodoro na NVS. Os componentes reutilizáveis de texto, lista, ícones e confirmação ficam em `src/ui/componentes/`.

A lógica independente do Cardputer fica em `include/core/` e é usada nos testes nativos. Em `src/ui/`, cada tela agrupa sua implementação e seus recursos. O tema é compartilhado entre as telas.

[main.cpp](src/main.cpp) inicializa o Cardputer e atualiza a tela ativa a cada passagem pelo `loop()`. A abertura usa o tempo decorrido desde a inicialização e não bloqueia a atualização do dispositivo.

| Arquivo | Responsabilidade |
|---|---|
| [Tema.h](src/ui/Tema.h) | Cores compartilhadas |
| [SequenciaAbertura.h](include/core/interface/SequenciaAbertura.h) | Tempos e etapas da abertura, com [testes sem placa](test/test_abertura/test_main.cpp) |
| [Abertura.cpp](src/ui/telas/abertura/Abertura.cpp) | Desenho do banner, inversão de cores e transição para a corrida |
| [Cachorro.cpp](src/ui/telas/abertura/Cachorro.cpp) | Desenho, movimento e liberação da memória da animação |
| [Aplicacao.cpp](src/app/Aplicacao.cpp) | Teclado, navegação e coordenação das telas |
| [Configuracoes.cpp](src/ui/telas/configuracoes/Configuracoes.cpp) | Edição dos ajustes e acompanhamento das operações do sistema |
| [NavegacaoExplorador.h](include/core/armazenamento/NavegacaoExplorador.h) | Regras de navegação do cartão, áudio, prévia e armazenamento interno |
| [Explorador.cpp](src/ui/telas/explorador/Explorador.cpp) | Execução de comandos e transições do explorador |
| [VistaExplorador.cpp](src/ui/telas/explorador/VistaExplorador.cpp) | Telas, rolagem e progresso das operações no cartão |
| [OperacaoSD.h](include/core/armazenamento/OperacaoSD.h) | Publicação do resultado, espera e cancelamento de leituras |
| [TarefaSD.cpp](src/services/armazenamento/TarefaSD.cpp) | Criação e encerramento de tarefas do SD no FreeRTOS |
| [EventosGlobais.cpp](src/app/EventosGlobais.cpp) | Bloqueio, avisos, energia e atualização do cabeçalho |
| [Notificacoes.h](include/core/bloqueio/Notificacoes.h) | Pilha de notificações, rodízio das cenas e limites da bateria baixa |
| [Chorinho.h](include/core/bloqueio/Chorinho.h) | Movimento do cachorro e dos objetos do bloqueio, com [testes sem placa](test/test_abertura/test_main.cpp) |
| [Cena.h](src/ui/telas/bloqueio/Cena.h) | Desenho das cenas do bloqueio em grade de 120 × 67 pontos |
| [Carrossel.cpp](src/ui/telas/menu/Carrossel.cpp) | Categorias e paginação do menu principal |
| [BarraStatus.cpp](src/ui/componentes/BarraStatus.cpp) | Atualização independente da hora, dos ícones e da bateria |
| [Desenho.h](include/core/interface/Desenho.h) | Trechos de ícones e atualização parcial das barras do gravador |
| [Submenus.cpp](src/ui/telas/menu/Submenus.cpp) | Desenho das listas e telas de Configurações |
| [Layout.h](src/ui/Layout.h) | Dimensões, espaçamentos, escalas de texto e linhas afetadas pela seleção |
| [Lista.h](src/ui/componentes/Lista.h) | Foco, valores, rolagem e redesenho parcial de listas |
| [Texto.h](src/ui/componentes/Texto.h) | Cabeçalhos, texto centralizado e dicas brancas na borda inferior |
| [Icones.h](src/ui/componentes/Icones.h) | Ícones do carrossel e dos submenus |
| [MenuPrincipal.h](include/core/interface/MenuPrincipal.h) | Categorias e ações sobre a [pilha de navegação](include/core/interface/Navegacao.h) |

Consulte o [guia da interface](docs/interface.md), os [testes do menu](test/test_navegacao/test_main.cpp) e a [especificação](docs/especificacao.md) do escopo futuro.

Use português em nomes próprios do projeto, comentários e mensagens. Preserve os identificadores exigidos pelas bibliotecas e ferramentas.
