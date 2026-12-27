# Plano do app Chaveiro

Mede os cortes de uma chave apoiada na tela e guarda o código dela. Com o código e o formato, um chaveiro pode fazer a cópia sem a chave original. O app não corta nem abre nada.

É um app em Lua, em `exemplos/apps/chaveiro`, copiado para `/apps/chaveiro` no cartão SD. A ideia vem do [Key Copier](https://github.com/zinongli/KeyCopier), do Flipper Zero.

**Situação:** app 0.1.0 escrito, conferido no computador com a API simulada. Falta rodar a suíte `test_chaveiro` e validar na placa. Usa apenas a [API 1](../apps/README.md), que o firmware já executa.

## O que faz

- Desenha a chave em tamanho real, conforme o formato escolhido.
- Ajusta a profundidade de cada corte até o desenho coincidir com a chave.
- Guarda até 20 chaves, com nome, formato e código.
- Oferece um formato livre, com medidas em milímetros.
- Corrige a escala da tela com uma moeda de 10 centavos.

**Fica fora da primeira versão:** chaves com cortes dos dois lados, de carro e de moto, e chaves tetra, de pontos ou com chip.

## Como medir

1. Escolha o formato e apoie a chave na tela, com o ombro na linha laranja e os cortes para cima. O ombro é o batente entre a cabeça e a lâmina.
2. Olhe de frente, com um olho fechado. O azul que aparece ao lado da chave é metal que não existe nela.
3. Desça cada corte até o azul sumir, e pare no primeiro ponto em que ele some.

A tela mostra 25 mm. Em chaves de seis cortes, a ponta não cabe. Ao chegar ao corte que falta, o app avança o desenho em dois cortes e pede para deslizar a chave. Os cortes já medidos servem de guia para o novo alinhamento.

## Controles

| Tecla | Ação |
|---|---|
| Esquerda e direita | Escolhem o corte |
| Baixo e cima | Deixam o corte mais fundo ou mais raso |
| Números | Definem a profundidade e passam ao próximo corte |
| Apagar | Volta o corte ao mais raso |
| `M` | Abre o menu: Formato, Salvar chave, Minhas chaves e Ajustar tela |

Em **Minhas chaves**, Enter abre e Apagar, duas vezes, exclui. Salvar com um nome existente substitui a chave. Esc sempre fecha o app, por regra da API.

Se a diferença entre cortes vizinhos passar do limite do formato, o app mostra **Salto raro: confira**, sem impedir a leitura.

## Formatos

A primeira versão usa os formatos de um lado só do Key Copier, sob licença MIT. O aviso de licença do autor acompanha o arquivo de formatos.

| Marca | Formatos |
|---|---|
| Yale | Y2, Y11 |
| Schlage | SC4, Everest 29 |
| Kwikset, Weiser | KW1, WR3 |
| Master Lock, American | M1, AM7 |
| Arrow, Sargent, Corbin, Russwin | AR4, S22, CO88, RU45 |
| National, Lockwood | NA12, NA25, LW4, LW5 |

São medidas de padrões americanos. Não há dados de marcas brasileiras, como Papaiz, Pado e Stam. Para elas, o formato livre permite informar cortes, primeiro corte, distância, altura da lâmina e passo. Nesse caso, o código vale como medida, não como código de fábrica.

## Escala

A tela de 1,14 polegada e 240 × 135 pixels tem cerca de 0,105 mm por pixel. O menor passo entre profundidades dos formatos, de 0,30 mm, ocupa quase 3 pixels. **Ajustar tela** muda a escala de 0,5% em 0,5%, até 5% para cada lado, com a moeda de 10 centavos de 20 mm entre duas linhas.

## Código

```text
exemplos/apps/chaveiro/
├── manifesto.json
├── principal.lua      teclas, telas e gravação
└── lib/
    ├── formatos.lua   medidas e aviso de licença
    └── chave.lua      contorno, limites e escala, sem desenho
```

O contorno é calculado por coluna: vale o corte mais fundo naquele ponto, com rampas de 45 graus.

## Dados salvos

```json
{
  "versao": 1,
  "ajuste": 0,
  "medidas": [5, 600, 400, 800, 50],
  "atual": {"nome": "Casa", "formato": "SC4", "cortes": [3, 5, 2, 6, 4, 1]},
  "chaves": [{"nome": "Casa", "formato": "SC4", "cortes": [3, 5, 2, 6, 4, 1]}]
}
```

- `atual` é a leitura em andamento. `medidas` guarda o último ajuste do formato livre, mesmo com outro formato em uso.
- Uma chave no formato livre guarda também as próprias medidas.
- Vinte chaves no pior caso ocuparam cerca de 2,4 KB na simulação, para um limite de 4 KiB.
- A leitura em andamento é gravada 2 segundos depois da última mudança, ao pausar e ao encerrar.
- Um campo inválido volta ao padrão, sem impedir a abertura.
- O arquivo não é criptografado. Quem tiver o cartão pode ler o código, que basta para copiar a chave. O manual recomenda nomes que não indiquem o endereço.

## Estágios

- [x] **C1 — Prévia:** página `artifacts/previa-chaveiro.html`, com cinco dos formatos e uma chave simulada sobre a tela. Aprovada em 26/12/2026.
- [ ] **C2 — App:** código em Lua e testes no computador. Pronto quando contorno, limites, chaves longas, formato livre e dados inválidos passarem nos testes. Código e testes escritos. O app passou nos mesmos cenários em LuaJIT, com a API simulada. Falta rodar `.\chorinho.cmd testar`.
- [ ] **C3 — Placa:** ajuste com a moeda e leitura de chaves próprias de código conhecido. Pronto quando três leituras seguidas da mesma chave derem o mesmo código, e ele for o correto.

## A avaliar na placa

- A moldura pode afastar a chave da tela ou impedir que o ombro chegue à linha laranja.
- A distância entre o vidro e a imagem muda a leitura conforme o ângulo do olhar.
- A tela pode apagar durante a medição, conforme o ajuste do aparelho.
