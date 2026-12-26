# Infravermelho

Caminho: **Módulos → Infravermelho**.

Abra **TV**, **Som**, **Ar-condicionado** ou **Enviar código**. As três grades permitem percorrer os botões com as setas. Os comandos das grades aparecem em cinza enquanto faltarem perfis de aparelhos. A temperatura inicial de 16 °C é uma indicação da grade e ficará ajustável com um perfil.

Em **Enviar código**, use ↑ e ↓ para escolher o campo. Em **Protocolo**, use ◀ e ▶ para alternar entre NEC e NEC estendido. Digite o endereço e o comando pelo teclado físico. Backspace apaga o último caractere no campo. O endereço aceita até dois dígitos em NEC e até quatro em NEC estendido. O comando aceita até dois em ambos. O prefixo `0x` é opcional. Os valores inválidos ficam em vermelho.

Enter abre a confirmação com **Cancelar** selecionado. Confira o endereço, o comando e o protocolo. Use ▶ para selecionar **Transmitir** e pressione Enter. Esc volta da confirmação ou interrompe uma transmissão ainda em curso.

O cabeçalho informa a disponibilidade do periférico e o resultado do envio. **Enviado** significa que o RMT concluiu a emissão de um quadro. A resposta só pode ser confirmada no aparelho de destino. O módulo funciona localmente, apenas em transmissão, com um quadro por envio. O Cardputer v1.1 tem emissor IR no GPIO44 e não tem receptor para captura ou aprendizagem. A validação física está pendente.
