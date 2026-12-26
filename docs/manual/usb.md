# USB

O dispositivo apresenta as interfaces de teclado HID, serial CDC e armazenamento MSC desde a inicialização. O microSD fica disponível ao computador durante **Transferências**. A porta COM pode mudar após a atualização. As teclas físicas só são transmitidas pelo cabo com o modo Teclado USB aberto.

## Transferências

**Módulos → USB → Transferências** compartilha o microSD inteiro pelo cabo USB de dados. Abra a unidade no Explorador do Windows ou no gerenciador de arquivos do Linux. Você pode copiar arquivos nos dois sentidos e escolher qualquer pasta do cartão, como `/scripts` ou `/audio`.

Ao terminar, ejete a unidade no computador antes de desconectar o cabo. Se o sistema oferecer apenas a opção de desmontar, desmonte todos os volumes do cartão e use **Esc → Enter** no Cardputer para encerrar. O firmware libera o cartão para uso local ao encerrar a sessão. Durante o compartilhamento, os recursos do Chorinho que usam o cartão ficam indisponíveis. O bloqueio não encerra a sessão.

## Teclado

**Módulos → USB → Teclado** permite digitar no computador usando o teclado físico do Cardputer. Use um cabo USB de dados, abra a opção e solte as teclas. O computador determina o layout de digitação. Use Fn com as setas para navegar, Fn com a tecla de crase para enviar Esc e Fn + Backspace para sair. O bloqueio encerra o modo teclado. Um aviso do relógio apenas pausa o envio enquanto estiver na tela.
