# Áudio

## Reprodutor

Coloque as faixas diretamente em `/audio` ou organize-as em subpastas por artista ou álbum. Para mover arquivos existentes, use **Arquivo → Cartão SD**.

Pressione `3`, abra **Reprodutor de áudio** e navegue com as setas e Enter. Na pasta `/audio`, Esc retorna a Ferramentas. A lista mostra pastas e arquivos `.mp3` e `.wav`. O reprodutor aceita MP3 e WAV PCM sem compressão (8 ou 16 bits, 8 a 48 kHz), mono ou estéreo.

O áudio é lido em blocos. Quando o MP3 não informa a duração, a tela mostra o tempo decorrido e a barra acompanha a posição no arquivo. A decodificação usa [dr_mp3](https://github.com/mackron/dr_libs/blob/dfbebc36e7a17a0f9511798c1bd77d96f0e74413/dr_mp3.h), incluído no projeto com a licença original.

- **Enter** inicia a faixa selecionada, pausa ou retoma. Ao terminar, Enter toca novamente.
- **Esc** para e volta à lista com a faixa selecionada.
- O volume segue **Configurações → Tela e Notificação → Áudio**. Bloquear a tela pausa a faixa. Use Enter para retomar. Um alarme toca junto com a faixa, sem pausá-la.

## Gravador

Caminho: **Ferramentas → Gravador**.

Ao abrir o gravador, o microfone mostra o espectro de frequências ao vivo, dos graves à esquerda aos agudos à direita. A prévia não grava no cartão.

- **Enter** inicia a gravação. Pressione novamente para pausar ou retomar.
- **Esc** encerra e salva a gravação, inclusive em pausa. Na prévia, Esc volta a Ferramentas.
- Depois de salvar, **Enter** abre uma nova prévia e **Esc** volta a Ferramentas.
- O bloqueio de tela encerra a captura e salva a gravação em andamento. Um aviso do relógio aparece sem som e a gravação continua.

As gravações ficam em `/audio/REC_XXXXXXXX.wav` no cartão SD. O gravador cria a pasta se necessário. Cada minuto de áudio PCM mono de 16 bits a 16 kHz ocupa cerca de 1,92 MB. Para ouvir, abra **Ferramentas → Reprodutor de áudio**.
