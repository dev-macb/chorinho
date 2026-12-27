# Scripts

**Módulos → USB → BadUSB** e **Módulos → Bluetooth → BadBLE** abrem a mesma simulação visual local. Em `/tools` na raiz do SD, coloque arquivos de texto UTF-8 com extensão `.txt`, `.duck` ou `.ducky`. Selecione um arquivo com as setas e pressione Enter para ver a prévia. Use as setas para mudar de página. No BadBLE, o cachorro gira durante a montagem e as leituras do cartão.

Enter inicia o destaque desde o começo, uma linha de tela a cada 900 ms, até o limite de 256 páginas. Durante a simulação, o LED fica vermelho e, no BadUSB, o ícone USB fica laranja. Com USB de dados ou carga detectada, o LED permanece verde. Enter ou Esc interrompe e mantém a página atual. Na prévia, Esc volta à lista. A simulação apenas exibe o texto na tela do Cardputer.

Se o cartão tiver uma pasta `/scripts` de uma versão anterior, o Chorinho a renomeia para `/tools` ao abrir a simulação ou exportar as configurações. Se as duas pastas já existirem, a simulação usa `/tools` e preserva o conteúdo de ambas.
