# Bloqueio e notificações

O bloqueio cobre a tela com um cenário animado que mostra o que está ativo. Ele não é uma proteção de acesso: G0 libera o aparelho sem senha.

| Arquivo | Responsabilidade |
|---|---|
| [Disfarce.h](../../include/core/bloqueio/Disfarce.h) | Entrada, saída e tempo da animação |
| [Notificacoes.h](../../include/core/bloqueio/Notificacoes.h) | Pilha de seis notificações e escolha da próxima cena |
| [Chorinho.h](../../include/core/bloqueio/Chorinho.h) | Movimento do cachorro e dos objetos |
| [Cena.h](../../src/ui/telas/bloqueio/Cena.h) | Desenho do quadro, sem alterar o motor |

## Controle

`Controle::atualizar` recebe o instante, G0, o estado do teclado e a presença de um aviso. O tempo da animação acumula só enquanto o cenário está visível. Ele para durante os avisos e com a tela apagada, e a cena continua do mesmo ponto. Ao desbloquear, o menu espera que as teclas pressionadas sejam soltas.

## Sinais

`EventosGlobais` reúne os sinais do aparelho em `Bloqueio::Sinais`. O estado do SD e do Bluetooth é lido a cada quadro. Os demais são lidos a cada cinco segundos ou quando a carga muda.

| Item | Condição | Ícone no cabeçalho |
|---|---|---|
| `Sd` | Cartão montado | Sim |
| `Relogio` | Contagem, soneca ou alarme ativo | Sim |
| `Bluetooth` | Controlador BLE ligado | Sim |
| `Wifi` | Wi-Fi ligado | Sim |
| `Baixa` | Entra em 15% e sai em 20% ou com carga confirmada | Não |
| `Carregando` | Carga confirmada ou indício de carga | Não |

Uma leitura de bateria indisponível, comum com USB conectado, mantém o estado anterior de bateria baixa.

## Escolha da cena

`Pilha::proxima` segue esta ordem:

1. A notificação nova mais recente que ainda não foi exibida.
2. A bateria baixa, se já passaram duas cenas desde a última vez.
3. O item que espera há mais tempo.
4. Sem outra notificação, a cena livre.

Uma cena termina após dez segundos, quando a função deixa de estar ativa ou quando chega outra notificação. A cena livre cede após oito segundos se houver alguma notificação. A troca sempre espera o fim do ciclo de movimento. Na cena livre, o cachorro sorteia entre passear, farejar, olhar para o lado e cochilar, sem repetir a ação anterior.

## Motor

`Motor::passo` avança a simulação em passos fixos de 40 ms. A maioria das cenas tem três etapas. A do relógio usa uma única corrida contínua atrás da bolinha:

| Etapa | Papel |
|---|---|
| 0 | Entrada: leva o cachorro e os objetos ao lugar |
| 1 | Prepara a pose e chama `comecarCiclo` |
| 2 | Repete o ciclo até que `mudou()` peça a troca e então desfaz as poses |

As ações de uma cena entram em uma fila de até oito tarefas, como `vai`, `anima`, `gesto` e `espera`. Depois de um atraso longo, `Bloqueio::atualizar` executa no máximo cinco passos, sem tentar recuperar todo o tempo.

## Desenho

A cena usa uma grade de 120 × 67 pontos com quatro bits de cor por ponto, ampliada duas vezes. As primeiras 11 linhas pertencem ao cabeçalho. O quadro atual é comparado com o anterior, e cada linha envia ao painel apenas o trecho alterado. Os dois quadros ocupam cerca de 8 KB.

## Como acrescentar uma notificação

1. Inclua o item em `Item`. Se ele tiver ícone, mantenha-o antes de `Baixa` e atualize `desenharIcones` em `BarraStatus.cpp`. Quatro ícones já ocupam todo o espaço à esquerda da hora.
2. Acrescente o sinal em `Sinais` e em `Motor::notificar`.
3. Escreva a função da cena com entrada, ciclo e saída e chame-a em `decidir`.
4. Desenhe o objeto em `Cena`.

Chame `comecarCiclo` quando a pose estiver pronta, pois é nesse momento que a vez do item é contada. Restaure na saída todas as poses alteradas, porque a cena seguinte parte delas.
