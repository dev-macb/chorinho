# Áudio

## Reprodutor

[Reprodutor.cpp](../../src/services/audio/Reprodutor.cpp) lê o arquivo aos poucos, no loop principal. Dois buffers de 8 KiB se alternam no canal 3 do alto-falante. Cada bloco tem até 50 ms de áudio e só é reutilizado depois que o alto-falante libera sua posição na fila. O volume é o geral do aparelho.

| Formato | Aceito |
|---|---|
| WAV | PCM sem compressão, 8 ou 16 bits, mono ou estéreo, de 8 a 48 kHz |
| MP3 | Decodificado em 16 bits pelo `dr_mp3`, com leitura em blocos de 20 KiB |

[Wav.h](../../include/core/audio/Wav.h) percorre até 128 blocos RIFF, ignora os desconhecidos e confere se a taxa e o alinhamento declarados combinam com o formato. Um bloco `data` antes de `fmt`, vazio ou desalinhado invalida o arquivo.

O progresso é contado em quadros PCM. Quando o MP3 não informa a duração, ele usa a posição de leitura, descontados os bytes ainda na fila do decodificador.

O reprodutor não avança para a próxima faixa nem permite buscar um ponto.

## Gravador

[Microfone.cpp](../../src/services/audio/Microfone.cpp) captura PCM mono de 16 bits a 16 kHz em blocos de 512 amostras, ou 32 ms. São 32.000 bytes por segundo. A saída de áudio fica suspensa durante a captura. [Som.h](../../src/services/audio/Som.h) reserva os canais 0 a 3 para prévia de volume, diagnóstico, avisos e reprodução, respectivamente.

O bloco só é gravado se tiver sido pedido com a gravação ativa. Isso evita que amostras anteriores ao início ou à retomada entrem no arquivo.

### Arquivo

1. O nome é `REC_` com oito dígitos hexadecimais sorteados, em `/audio`. O arquivo é criado sem sobrescrever outro, com até oito tentativas.
2. Um cabeçalho provisório de 44 bytes é gravado com tamanho zero.
3. Ao encerrar, o cabeçalho é regravado com o tamanho final.

Se a energia cair antes do terceiro passo, o arquivo fica sem o tamanho final e o reprodutor não o abre. A gravação para sozinha perto de 2 GiB, e um arquivo sem áudio é removido. Sem dados do microfone por 1.500 ms, a captura é encerrada com erro.

### Espectro

[Captura.h](../../include/core/audio/Captura.h) aplica uma janela de Hann às primeiras 256 amostras do bloco e calcula uma FFT de 256 pontos. As 127 faixas úteis são agrupadas em 28 barras, cada uma com o pico do grupo em escala logarítmica. A altura vai de 0 a 46 pixels, e a queda é limitada a 4 por análise para suavizar o movimento. O painel atualiza no máximo a cada 60 ms.
