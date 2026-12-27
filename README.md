# Chorinho 🐶

Firmware em português para o **M5Stack Cardputer v1.1**, com ferramentas para o dia a dia e um cachorro animado que faz companhia na tela de bloqueio.

## O que ele faz

- **Apps:** instala e gerencia programas Lua no microSD pela API 1. O Ventura é um exemplo de jogo de dados.
- **Relógio:** alarmes, cronômetro, temporizador e Pomodoro.
- **Áudio:** toca MP3 e WAV e grava pelo microfone.
- **Arquivos:** organiza o cartão SD, abre textos e imagens e transfere arquivos por USB.
- **Teclado:** funciona como teclado USB ou Bluetooth.
- **Wi-Fi:** busca redes de 2,4 GHz, conecta e, se você pedir, lembra uma delas.
- **Infravermelho:** envia códigos NEC e comandos de perfis `.ir` para TV, som e ar-condicionado.
- **Bloqueio:** as cenas do cachorro mostram o que está ativo no aparelho.

O projeto está em desenvolvimento, na versão `0.2.0-dev`. O [manual](docs/manual/README.md#mapa-dos-menus) mostra o que já funciona em cada menu.

## Como começar

Para baixar o firmware publicado, acesse [GitHub Releases](https://github.com/dev-macb/chorinho/releases).

[Prepare o ambiente](docs/desenvolvimento/README.md#instalação-no-windows-x64) no Windows e, na raiz do projeto, compile o firmware:

```powershell
.\chorinho.cmd compilar
```

Esse comando não grava a placa. Antes da primeira gravação, faça o [backup da flash](docs/desenvolvimento/recuperacao.md) e siga as [instruções de gravação](docs/desenvolvimento/README.md#gravação-na-placa).

## Saiba mais

- [Manual de uso](docs/manual/README.md): telas, teclas e opções.
- [Instalação de apps](docs/manual/apps.md) e [guia da API 1](docs/apps/README.md).
- [Desenvolvimento](docs/desenvolvimento/README.md): instalação, testes e como contribuir com código.
- [Documentação completa](docs/README.md): arquitetura, hardware e demais guias técnicos.
