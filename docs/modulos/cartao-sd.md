# Cartão SD

[Cartao.cpp](../../src/services/armazenamento/Cartao.cpp) concentra a montagem em `/sd`, a listagem e as operações de arquivo. As telas que usam esse serviço estão em [explorador](explorador.md), e as regras de acesso simultâneo, em [concorrência](../arquitetura/concorrencia.md#posse-do-cartão).

## Montagem

`conectar` abre o barramento SPI a 25 MHz, monta o FAT sem formatar e lê o primeiro setor. Uma cópia desse setor identifica o cartão durante a sessão. `presente` repete a leitura, e as escritas do explorador comparam o resultado com a cópia.

A montagem falha se o cartão estiver compartilhado pelo USB.

## Listagem

O diretório é lido inteiro a cada página, mas só quatro entradas ficam na memória. A página é encontrada a partir de uma **referência**, que é a entrada na borda da página anterior ou a pasta de onde o usuário voltou:

1. Cada entrada lida é comparada com a referência.
2. As menores entram na faixa `antes`, que mantém as últimas.
3. As maiores entram na faixa `depois`, que mantém as primeiras.

A memória não cresce com a pasta. O custo é percorrer o diretório inteiro a cada troca de página.

A ordenação põe pastas primeiro, ignora maiúsculas e agrupa as letras acentuadas do português com a letra base. Nomes equivalentes são desempatados byte a byte. Filtros limitam a lista a áudio ou scripts.

## Limites

| Item | Limite |
|---|---|
| Nome | 255 bytes, sem `/ \ : * ? " < > \|` nem caracteres de controle, espaço nas pontas ou ponto final |
| Caminho da pasta | 255 bytes, incluindo `/sd`, e 32 níveis |
| Entradas por página | 4 |
| Copiar e mover | Um arquivo por vez. Pastas não são aceitas |
| Excluir | Arquivos e pastas vazias |

## Operações

**Copiar.** Usa blocos de 8 KiB e confere o espaço livre antes de começar. O destino é aberto com `O_CREAT | O_EXCL`, portanto um arquivo existente nunca é sobrescrito. Ao final, o tamanho é conferido. Em caso de falha ou cancelamento, o arquivo recém-criado é removido. Se a remoção também falhar, a tela avisa que restou um arquivo parcial.

**Mover.** Espera um segundo, em que ainda é possível cancelar, e renomeia dentro do mesmo volume. Os dados não são copiados.

**Excluir.** Confere o tipo e o conteúdo antes de chamar `unlink` ou `rmdir`. O foco passa para o item seguinte ou, no fim da lista, para o anterior.

**Formatar.** Recria o volume como FAT ou FAT32 com `f_mkfs` e monta novamente. A unidade é a que o driver atribuiu ao montar.

## Cancelamento da transferência

Um único inteiro atômico guarda o progresso e o pedido de cancelamento:

| Valor | Significado |
|---|---|
| -1 | Cancelada |
| 0 a 99 | Porcentagem em andamento |
| 100 | Finalizando, não aceita mais cancelamento |
| 101 | Concluída |

Tanto o avanço quanto o cancelamento usam comparação e troca. Assim, Esc e a conclusão não podem vencer ao mesmo tempo.

## Memória interna

[Interno.cpp](../../src/services/armazenamento/Interno.cpp) monta o SPIFFS apenas para consultar o uso, com `format_if_mount_failed` desativado, e desmonta se foi ele quem montou.
