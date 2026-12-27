# Plano do app Placar

Marcador de pontos livre, para qualquer jogo. O app só soma, tira e guarda os pontos. Quem joga decide as regras e quem venceu.

É um app em Lua, em `exemplos/apps/placar`, copiado para `/apps/placar` no cartão SD.

**Situação:** prévia pronta, aguardando aprovação. Usa apenas a [API 1](../apps/README.md), que o firmware já executa.

## O que faz

- De dois a quatro jogadores ou times, com nome e cor.
- Soma e tira pontos, de um em um ou por um valor digitado.
- Desfaz as últimas 20 mudanças.
- Continua de onde parou ao reabrir.

**Fica fora:** modelos de jogos, limite de pontos, aviso de vitória, contagem de partidas e cronômetro, que já existe no Relógio.

## Controles

| Tecla | Ação |
|---|---|
| Esquerda e direita | Escolhem o jogador |
| Cima e baixo | Somam ou tiram 1 ponto, ou o valor digitado |
| Números e Enter | Somam o valor digitado, de até três dígitos |
| `-` antes do número | Tira o valor digitado |
| Apagar | Apaga o dígito. Sem nada digitado, desfaz a última mudança |
| `M` | Abre o menu |

O menu tem quatro opções:

| Opção | Efeito |
|---|---|
| Voltar | Retorna ao placar |
| Zerar pontos | Zera todos. Apagar desfaz, por isso não há confirmação |
| Jogadores | Muda entre 2, 3 e 4. Quem sai da tela mantém os pontos |
| Nomes | Edita o nome de cada um, com até 10 caracteres |

Esc sempre fecha o app, por regra da API, e a partida continua salva. As teclas `;`, `.`, `,` e `/` são as setas e não entram nos nomes.

## Tela

A área é de 240 × 114 pixels, com o rodapé em y = 101.

| Jogadores | Divisão | Escala dos números |
|---|---|---|
| 2 | Duas colunas de 118 pixels | 6 (três dígitos ocupam 102 × 42) |
| 3 | Três colunas de 78 pixels | 4 (68 × 28) |
| 4 | Grade de 2 × 2, com 118 × 48 | 4 (68 × 28) |

- O total vai de -999 a 999. Com sinal de menos, a escala diminui até caber.
- Nome no topo de cada espaço e contorno colorido no jogador escolhido.
- Cores: azul, laranja, verde e roxo. A paleta atual do firmware não tem roxo e o mostraria quase branco. Se ela não ganhar cores próprias por app, o quarto jogador usa vermelho.
- O valor digitado aparece no rodapé, por exemplo `+37 para Ana`.
- Ao mudar, o número dá um pulo curto e toca um tom: agudo ao somar, grave ao tirar.
- Sem animação, `atualizar` retorna `false`, para economizar bateria.

## Código

```text
exemplos/apps/placar/
├── manifesto.json
├── principal.lua      teclas, telas e gravação
└── lib/
    └── pontos.lua     soma, limites e desfazer, sem desenho
```

Para desfazer, o app guarda os quatro totais antes de cada mudança. Assim, a mesma lógica serve para somar, tirar e zerar.

## Dados salvos

```json
{
  "versao": 1,
  "jogadores": 2,
  "escolhido": 1,
  "nomes": ["Jogador 1", "Jogador 2", "Jogador 3", "Jogador 4"],
  "pontos": [7, 9, 0, 0],
  "desfazer": [[6, 9, 0, 0], [6, 8, 0, 0]]
}
```

- Fica abaixo de 1 KiB, para um limite de 4 KiB.
- Grava 2 segundos depois da última mudança, ao pausar e ao encerrar.
- Um campo inválido volta ao padrão, sem impedir a abertura.
- Se o cartão falhar, o Chorinho avisa ao sair do app.

## Estágios

- [ ] **P1 — Prévia:** página `artifacts/previa-placar.html` com dois, três e quatro jogadores, menu e nomes. Página pronta e testada no navegador. Falta o usuário aprovar.
- [ ] **P2 — App:** código em Lua e testes no computador, com a API simulada do Ventura em uma pasta comum. Pronto quando soma, limites, desfazer, nomes e dados inválidos passarem nos testes.
- [ ] **P3 — Placa:** uso real com dois e quatro jogadores, com bloqueio e reabertura no meio. Pronto quando a leitura for boa a um metro e a memória da Lua ficar abaixo de 40 KiB.

O P3 pode ser feito junto com os itens do [roteiro de apps](../desenvolvimento/testes.md#apps-lua) ainda abertos.

## A avaliar na placa

A tela pode apagar entre as jogadas, conforme o ajuste do aparelho. Se atrapalhar, a API pode ganhar uma função para mantê-la acesa.
