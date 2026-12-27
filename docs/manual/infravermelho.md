# Infravermelho

Caminho: **Módulos → Infravermelho**.

Abra **Enviar código**, **TV**, **Som** ou **Ar-condicionado**. Os três aparelhos usam perfis gravados no cartão SD.

## Perfis de aparelhos

Copie arquivos `.ir`, no formato do Flipper Zero, para a pasta do aparelho:

| Aparelho | Pasta no cartão |
|---|---|
| TV | `/infravermelho/tv` |
| Som | `/infravermelho/som` |
| Ar-condicionado | `/infravermelho/ar` |

As pastas são criadas ao abrir cada opção. Há perfis prontos em [exemplos/infravermelho](../../exemplos/infravermelho/LEIAME.md). A lista mostra até 64 perfis por aparelho. Escolha um com ↑ e ↓ e pressione Enter. Depois de aberto, o perfil fica na memória. O último perfil usado recebe o foco até o aparelho ser reiniciado.

- **TV e Som** mostram botões. Escolha com as setas e pressione Enter para enviar. Os botões sem comando no perfil ficam em cinza.
- **Ar-condicionado** mostra a lista de comandos do arquivo, porque cada controle grava os seus. Muitos enviam o estado completo: escolher `22 °C` também define o modo e a ventilação gravados no perfil.

O envio nessas telas é imediato, sem confirmação. **Sem suporte** indica um protocolo desconhecido ou um sinal longo demais. São aceitos NEC, NEC estendido, Samsung32, SIRC (Sony) e sinais brutos. Perfis RC5 e RC6, comuns em aparelhos Philips, ainda não funcionam.

## Enviar código

Em **Enviar código**, use ↑ e ↓ para escolher o campo. Em **Protocolo**, use ◀ e ▶ para alternar entre NEC e NEC estendido. Digite o endereço e o comando pelo teclado físico. Backspace apaga o último caractere no campo. O endereço aceita até dois dígitos em NEC e até quatro em NEC estendido. O comando aceita até dois em ambos. O prefixo `0x` é opcional. Os valores inválidos ficam em vermelho.

Enter abre a confirmação com **Cancelar** selecionado. Confira o endereço, o comando e o protocolo. Use ▶ para selecionar **Transmitir** e pressione Enter. Esc volta da confirmação ou interrompe uma transmissão ainda em curso.

Durante o envio, o LED fica azul. Com alimentação detectada, ele continua verde. O cabeçalho informa a disponibilidade do periférico e o resultado do envio. **Enviado** significa que o RMT concluiu a emissão de um quadro. A resposta só pode ser confirmada no aparelho de destino. O módulo funciona localmente, apenas em transmissão. O Cardputer v1.1 tem emissor IR no GPIO44 e não tem receptor para captura ou aprendizagem. A validação física está pendente.
