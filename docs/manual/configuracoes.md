# Configurações

## Data e Hora

Em **Configurações → Data e Hora**, use esquerda e direita para selecionar hora, minuto, dia, mês ou ano. Cima e baixo alteram o campo em azul. Enter aplica a hora local no formato de 24 horas e zera os segundos. Esc cancela.

O menu e o disfarce usam o relógio do sistema. Sem hora válida, o editor começa à meia-noite da data de compilação. Após perda de alimentação, confira a hora e reajuste se necessário. Não há sincronização automática pela rede.

## Tela e Notificação

Em **Configurações → Tela e Notificação**, use cima e baixo para selecionar a opção e as setas laterais para alterar o valor. Enter em um dos ajustes salva as quatro opções. Esc, Backspace ou Voltar descartam as alterações.

- **Brilho** varia de 5% a 100% em passos de 5 pontos percentuais, com prévia imediata. O padrão é 80%.
- **Áudio** ajusta o volume de 0% a 100% em passos de 5 pontos percentuais. Cada mudança produz um bip curto, exceto em 0% (mudo). O padrão é 30%.
- **Apagar tela após** permite escolher Nunca (padrão), 15 s, 30 s, 1 min, 2 min, 5 min ou 10 min. A inatividade coloca o painel em repouso, apaga a iluminação e suspende o desenho. Áudio, gravação, operações no SD, conexões HID, busca BLE, transmissão IR e simulação continuam em segundo plano. A primeira tecla reacende a tela sem executar ações nem enviar um relatório HID com essa tecla.
- **Iniciar na tela de bloqueio** começa em Não. Escolha Sim para abrir a tela de bloqueio após a animação. G0 continua disponível nos dois modos.

Com USB de dados ou carga detectada, a tela fica no brilho máximo e o ajuste salvo volta a valer quando a indicação termina. O motivo está em [Energia](#energia).

## Energia

Em **Configurações → Energia → Reiniciar**, confirme o reinício com a seta direita e Enter. A opção inicial é Cancelar. As preferências são mantidas.

Em **Configurações → Energia → Consultar Bateria**, a tensão em mV e o percentual estimado, marcado com `~`, vêm da mesma leitura. O firmware amostra o ADC nativo uma vez por segundo e usa a mediana de três leituras para reduzir oscilações. A tela atualiza os números a cada cinco segundos. Após três amostras inválidas seguidas, indica bateria indisponível.

**USB ativo** indica comunicação de dados com o computador. Durante o USB de dados ou uma indicação de carga, a consulta exibe a tensão e oculta o percentual. O percentual volta após dez segundos sem esses sinais, para aguardar a estabilização da leitura.

**Indício de carga** aparece se a tensão filtrada subir 30 mV entre médias de cinco amostras. Uma queda de 25 mV a partir do pico ou cerca de 90 segundos sem alta relevante limpam o indício. Após mudanças na iluminação ou na atividade dos periféricos acompanhados, o firmware preserva um indício ativo e estabelece uma nova referência de tensão após a estabilização. No Cardputer v1.1, variações no consumo podem parecer carga e uma carga lenta pode passar despercebida.

A barra verde, o ícone USB e o LED verde indicam alimentação detectada por USB de dados ou por indicação de carga. A alimentação que ele compartilha com a luz de fundo fica em potência máxima nesse período, inclusive com o painel em repouso. Quando a indicação termina, o firmware restaura o brilho configurado ou desliga a iluminação se o painel continuar em repouso. [Medição no Cardputer v1.1](https://docs.m5stack.com/en/core/Cardputer_v1.1)

## Armazenamento

Em **Configurações → Armazenamento → Formatar cartão SD**, o firmware verifica a leitura do cartão e abre a confirmação com **Cancelar** selecionado. Esc ou Enter em Cancelar retorna a Armazenamento. Seta direita e Enter em **Formatar** apagam todos os dados e recriam o volume FAT/FAT32. Faça backup antes. Não remova o cartão nem desligue o aparelho durante a operação.

Abra **Configurações → Armazenamento → Restaurar padrões** para limpar as preferências do Chorinho, inclusive os alarmes, a duração do Pomodoro e a [rede Wi-Fi lembrada](wifi.md#lembrar-a-rede), e reiniciar com brilho de 80%, volume de 30%, tempo de inatividade em Nunca, início no menu e ambos os rádios desligados. O cartão SD e os demais espaços da NVS são preservados.

A confirmação começa em **Cancelar**. Use a seta direita e Enter para executar. Esc ou Backspace cancela mesmo com a ação selecionada. Se a limpeza falhar, o dispositivo exibe um erro e não reinicia.

## Perfil no cartão SD

Em **Configurações → Armazenamento**, use **Salvar no SD** para exportar o perfil atual para `/chorinho.json`. A confirmação avisa que o arquivo existente será substituído. Antes de gravar o perfil, o firmware cria as pastas `/audio` e `/scripts` que faltarem na raiz do cartão. O conteúdo das pastas existentes é preservado. Se algum desses nomes já pertencer a um arquivo, o salvamento é interrompido e a tela indica qual caminho verificar. Use **Ler do SD** para validar o perfil, gravá-lo na NVS e reiniciar. A seleção inicial é Cancelar nas duas ações. Escolha a ação à direita e pressione Enter para confirmar.

O [exemplo de fábrica](../chorinho.json) pode ser copiado para a raiz do cartão. A inicialização normal usa a NVS e independe do cartão. O firmware lê as chaves das versões anteriores até salvar o novo perfil. Restaurar padrões também redefine os extras e preserva o arquivo do cartão.

Os campos aceitos e os limites estão no [formato do perfil](../arquitetura/persistencia.md#formato-do-perfil). Evite incluir segredos, pois o arquivo contém texto simples.

O firmware verifica a escrita em `chorinho.tmp` antes de substituir o arquivo anterior. Se houver interrupção e aparecer um aviso de recuperação, confira `chorinho.json`, `chorinho.tmp` e `chorinho.bak` em um computador. Preserve a cópia válida e mova os auxiliares para fora da raiz antes de exportar de novo.

## Conectividade

Em **Configurações → Conectividade**, use as setas verticais para escolher Wi-Fi ou Bluetooth e Enter para ligar ou desligar. Voltar e Esc retornam a Configurações. A tela indica o estado de cada rádio. A mudança vale na hora e é salva na NVS para ser reaplicada nos próximos boots. Ambos começam desligados.

O Wi-Fi funciona em modo estação. Desligá-lo encerra a [conexão](wifi.md#conexão). Bluetooth ativa o controlador BLE do ESP32-S3. Ligar um rádio não inicia conexão, anúncio, busca ou pareamento. Se a gravação falhar, o firmware tenta desfazer a mudança e exibe um aviso.

## Sobre

Em **Configurações → Sobre**, pressione Enter para consultar a versão do Chorinho, o modelo e a frequência da CPU, a RAM interna disponível para alocação (heap livre, total e mínimo livre desde a inicialização) e a capacidade da flash. Os valores são lidos ao abrir a tela. Enter, Esc ou Backspace retorna a Configurações com Sobre selecionado.
