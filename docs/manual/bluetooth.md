# Bluetooth

## Enumerar

Caminho: **Módulos → Bluetooth → Enumerar**.

O cachorro gira durante a busca passiva de cinco segundos. A tela lista até 32 dispositivos anunciantes por intensidade do sinal (RSSI), do maior para o menor. Quando o anúncio não inclui um nome, aparece o endereço anunciado.

Use cima e baixo para percorrer a lista e Enter para ver nome, endereço e sinal. **Nova busca** substitui a lista. Esc volta ou cancela a busca em andamento. Uma busca já iniciada pode terminar durante o bloqueio, e o resultado fica disponível ao voltar. O rádio retorna ao estado anterior após a busca. A tela consulta apenas os dados de anúncio e não conecta nem pareia.

## Teclado

**Módulos → Bluetooth → Teclado** permite digitar pelo teclado físico do Cardputer em um computador ou celular com suporte a teclado BLE. Abra a opção e procure **Chorinho** em **Parear novo dispositivo** nas configurações Bluetooth do Android. Siga o que aparece no Cardputer:

- **Compare os códigos.** Se os seis dígitos coincidirem, pressione **Enter** no Cardputer e confirme também no Android. Se forem diferentes, pressione **Backspace** para recusar.
- **Digite o código aqui.** Digite no Cardputer os seis dígitos que aparecem no outro dispositivo e pressione **Enter**. **Backspace** apaga o último dígito.
- **Código de pareamento.** Digite no outro dispositivo os seis dígitos que aparecem no Cardputer.

O cachorro gira durante a inicialização e as esperas de conexão. Solte as teclas e aguarde **Teclado ativo**.

Se o outro dispositivo já tiver um pareamento do firmware anterior, remova **Chorinho** das configurações Bluetooth dele antes de parear de novo. Em caso de falha, a tela indica a etapa e a serial a 115200 baud registra eventos com o prefixo `BLE:`. Para verificar a reconexão, saia com Fn + Backspace, abra o teclado novamente e confirme se o outro dispositivo volta a receber teclas.

Use Fn com as setas para navegar, Fn com a tecla de crase para enviar Esc e **Fn + Backspace** para sair. O bloqueio suspende o envio de teclas, preserva uma conexão pronta e encerra tentativas de pareamento em andamento. Um aviso do relógio apenas pausa o envio enquanto estiver na tela. Ao voltar, solte as teclas para retomar a digitação. Se o outro dispositivo se desconectar durante a pausa, o Chorinho volta a anunciar o teclado quando a tela do teclado reaparecer. Ao sair, o firmware restaura o estado anterior do rádio e mantém a preferência salva em Conectividade.

## SpamBLE

**SpamBLE** aparece como **Em desenvolvimento** no menu Bluetooth.
