# Apps no cartão microSD

O firmware padrão do Chorinho (`cardputer`) abre apps Lua pelo menu **Apps → Instalados**. Você pode instalar ou atualizar um app copiando arquivos para o microSD. Este guia usa o [Ventura 0.2.0](../../exemplos/apps/ventura/manifesto.json), um jogo de dados incluído como exemplo no repositório.

## Instalar o Ventura

1. Abra o microSD no computador com um leitor de cartões ou use [**Módulos → USB → Transferências**](usb.md#transferências). Antes de compartilhar o cartão, volte ao menu principal para encerrar a sessão de **Instalados** ou **Gerenciar**.
2. Na raiz do cartão, crie a pasta `apps` se ela ainda não existir. Copie a pasta inteira [`ventura`](../../exemplos/apps/ventura) para dentro de `apps`. Se o app veio compactado, extraia o pacote antes de copiar.
3. Confira se `manifesto.json` e `principal.lua` ficaram diretamente em `/apps/ventura`, junto com a pasta `lib`. Ejete o cartão ou encerre a transferência USB conforme o guia.
4. No Cardputer, abra **Apps → Instalados**, selecione **Ventura** e pressione **Enter**.

```text
/apps/ventura/
├── manifesto.json
├── principal.lua
└── lib/
    ├── dados.lua
    └── regras.lua
```

O nome da pasta precisa coincidir com o `id` no manifesto, incluindo as minúsculas. Ao atualizar o Ventura, mantenha a pasta `ventura` e substitua os arquivos do pacote. Preserve `ventura/salvos/` para manter as preferências e os recordes. A nova versão vale na próxima abertura do app.

## Jogar

| Tecla | No Ventura |
|---|---|
| `,` e `/` | Diminuir ou aumentar a quantidade de dados ou moedas, de 1 a 6 |
| `;` e `.` | Trocar o tipo entre moeda, D4, D6, D8, D10, D12 e D20 |
| Enter ou Espaço | Rolar os dados ou lançar as moedas. Durante a rolagem, mostrar o resultado |
| `H` | Abrir ou fechar o histórico de rolagens da sessão, fora da animação |
| Esc (tecla de crase) | Sair do app e voltar à lista |

A moeda dá cara, com um rosto, ou coroa. Com duas ou mais, o número mostra quantas deram cara. Moedas não têm recorde.

O Ventura guarda a última quantidade, o tipo de dado e os recordes no cartão. O histórico em `H` começa vazio a cada abertura. G0 ativa o bloqueio do Chorinho. O app também pausa durante um aviso do relógio ou quando a tela apaga. A primeira tecla para reacender a tela é consumida pelo sistema.

## Medir uma chave com o Chaveiro

Copie a pasta [`chaveiro`](../../exemplos/apps/chaveiro) para `/apps`, como no Ventura. Na primeira vez, abra **M → Ajustar tela**, apoie uma moeda de 10 centavos e use `,` e `/` até as linhas encostarem nas bordas dela.

1. Em **M → Formato**, escolha o modelo da chave. Para marcas fora da lista, use **Livre** e informe as medidas em milímetros.
2. Apoie a chave na tela, com os cortes para cima e o ombro na linha laranja. O ombro é o batente entre a cabeça e a lâmina.
3. Olhe de frente, com um olho fechado. Desça cada corte até o azul sumir, e pare no primeiro ponto em que ele some.
4. Se o app pedir, deslize a chave para a esquerda e alinhe pelos cortes já medidos.
5. Em **M → Salvar chave**, digite um nome e pressione **Enter**.

| Tecla | No Chaveiro |
|---|---|
| `,` e `/` | Escolher o corte |
| `.` e `;` | Deixar o corte mais fundo ou mais raso |
| Números | Definir a profundidade e passar ao próximo corte |
| Apagar | Voltar o corte ao mais raso. Em **Minhas chaves**, duas vezes, excluir a chave |
| `M` | Abrir o menu ou voltar |

O aviso **Salto raro: confira** indica uma diferença incomum entre cortes vizinhos. Os códigos ficam sem criptografia no cartão, e um deles basta para copiar a chave. Evite nomes que indiquem o endereço e meça só chaves suas ou com autorização do dono.

## Gerenciar apps

Abra **Apps → Gerenciar**. A tela tem três opções:

| Opção | Efeito |
|---|---|
| **Atualizar lista** | Relê o cartão |
| **Som dos apps** | Liga ou desliga os sons dos apps Lua, respeitando o volume geral do aparelho |
| **Projetos** | Abre a lista de apps do cartão e mostra a quantidade |

Em **Projetos**, selecione um app e pressione **Enter** para ver os detalhes. Pressione **Enter** novamente para abrir **Ações do app**.

| Ação | Efeito |
|---|---|
| **Ocultar** | Retira o app de **Instalados** e mantém a pasta, os dados e a entrada em **Projetos** |
| **Mostrar** | Torna o app visível em **Instalados**, se ele estiver válido |
| **Apagar dados** | Solicita confirmação e apaga só os dados salvos, como recordes e preferências. O app continua instalado |
| **Remover** | Solicita confirmação e apaga a pasta do app, incluindo os dados salvos. Se for reinstalado, o app volta visível. **Cancelar** é a seleção inicial |

Se aparecer um pedido para substituir `config.json`, a configuração global do cartão está inválida. Confirme a substituição para gravar os ajustes ou cancele para preservar o arquivo. A remoção pelo menu exige um nome de pasta válido e aceita até quatro níveis de subpastas. Aguarde a tela de conclusão antes de retirar o cartão.

## Resolver problemas

| Sintoma | O que conferir |
|---|---|
| **Cartão indisponível** ou **Cartão removido** | Recoloque o microSD, encerre **Transferências** se estiver ativa e use **Enter** para tentar novamente |
| **Nenhum app em /apps** | Confira a raiz do cartão e a estrutura da pasta. Evite caminhos duplicados como `/apps/ventura/ventura/` |
| O app aparece em **Gerenciar → Projetos**, mas não em **Instalados** | Abra os detalhes. Se estiver oculto, escolha **Mostrar**. Para uma recusa, confira o arquivo ou a versão da API indicados |
| **Limite de 32 apps** | O catálogo atingiu o limite. Mova pastas que não usa para fora de `/apps` e use **Atualizar lista** |
| Erro ao abrir ou durante o uso | Anote a mensagem exibida. Consulte os [limites da API 1](../apps/README.md#limites-de-execução) e a versão do app |
| Falha ao gravar `salvos/estado.json` | Confira se o cartão continua inserido, gravável e com espaço. A última mudança pode não ter chegado ao cartão |
| Remoção incompleta | Recoloque o cartão, atualize a lista e confira os arquivos restantes antes de tentar de novo. Use o computador para pastas fora dos limites do menu |

Instale apps de fontes em que você confia. Para criar ou publicar um pacote, siga o [guia de desenvolvimento de apps](../apps/README.md).
