# Arquivos

## Cartão SD

Caminho: **Arquivo → Cartão SD**.

Ao abrir, o Chorinho tenta montar o microSD sem formatar e mostra espaço total, usado e livre do sistema de arquivos em unidades decimais (1 GB = 1.000 MB). O cachorro gira por pelo menos um segundo na montagem e nas novas tentativas. Nas pastas, a animação aparece se a leitura passar de 120 ms. Esc solicita a saída assim que a leitura terminar. A barra indica a porcentagem usada.

Enter abre a raiz. Após Voltar, aparecem as pastas em ordem alfabética e depois os arquivos, também em ordem alfabética, com fonte regular. O explorador relê o diretório a cada troca de página para manter o consumo de memória limitado. Use cima e baixo para percorrer a lista em páginas de quatro linhas. As setas na lateral indicam páginas disponíveis. A lista usa os mesmos ícones de seleção e cores dos submenus e abrevia nomes longos com reticências.

Enter abre pastas ou mostra os detalhes do arquivo. A tela apresenta extensão, tamanho decimal, bytes, última modificação registrada no cartão e pasta. A data depende do relógio que gravou o arquivo. As setas laterais percorrem nomes longos nos detalhes. Esc ou Backspace sobe um nível mantendo o foco. Saia do resumo para desmontar o cartão antes de removê-lo.

Para formatar, acesse **Configurações → Armazenamento → Formatar cartão SD**.

A navegação não altera os arquivos. O caminho da pasta admite até 32 níveis e 255 bytes incluindo o prefixo `/sd`. Se o cartão estiver ausente ou houver erro de leitura, verifique o encaixe e pressione Enter para tentar novamente. Esc retorna ao menu Arquivo.

## Ações do explorador

Na lista do cartão, pressione **A** para abrir **Ações**. Com um item selecionado, a ordem é **Voltar**, **Nova pasta**, **Novo arquivo de texto**, **Renomear**, **Copiar**, **Mover**, **Colar** e **Excluir**. **Nova pasta** cria uma pasta no diretório aberto, inclusive quando a seleção está em Voltar. **Renomear** aparece com um arquivo ou pasta selecionado. Em arquivos, o cursor começa antes da extensão. Para **Copiar** ou **Mover**, selecione um arquivo e escolha a ação. Abra a pasta de destino e use **A → Colar**, inclusive sobre Voltar. O destino é sempre a pasta aberta. X limpa a seleção pendente. A transferência é de um arquivo por vez, dentro do cartão SD.

Se o nome já existir, informe outro nome ou pressione Esc para voltar. O destino existente é preservado. Na cópia, a barra acompanha os bytes transferidos. Esc interrompe a cópia e o firmware tenta remover o arquivo parcial. Para mover, a barra indica o prazo de um segundo para cancelar antes da troca de caminho no cartão. Após a conclusão, o foco passa para o arquivo no destino. Não remova o cartão durante a transferência.

Digite o nome e use Backspace para apagar. Fn com esquerda ou direita move o cursor. Fn com cima ou baixo vai ao início ou fim. Enter salva e volta à lista. Esc cancela a edição e retorna às ações. O explorador recusa nomes inválidos ou já existentes. Não remova o cartão durante a gravação.

**Excluir** remove um arquivo ou uma pasta vazia. Confira o nome na confirmação. Nomes longos deslizam na tela. A seleção começa em **Cancelar**. Use a seta direita e Enter para confirmar no botão vermelho **Excluir**. Esc volta às ações. A exclusão é permanente. Pastas com conteúdo são preservadas.

**Novo arquivo de texto** cria um arquivo vazio na pasta aberta. O nome inicial é `nota.txt`. Você pode usar qualquer uma das extensões aceitas pelo editor. Se já existir um arquivo com o mesmo nome, escolha outro. Abra os detalhes de um arquivo compatível com **Enter** e pressione **E** para editar. A prévia continua disponível com **Enter** na tela de detalhes.

### Editor de texto

O editor aceita arquivos UTF-8 de até 8 KiB com as extensões `.txt`, `.md`, `.csv`, `.tsv`, `.json`, `.ini`, `.cfg`, `.conf`, `.yaml`, `.toml` e `.lua`. Todos abrem como texto simples. Digite normalmente, use **Backspace** para apagar, **Tab** para inserir uma tabulação, **Enter** para inserir uma quebra de linha e **Fn + setas** para mover o cursor. O cabeçalho exibe linha e coluna e marca alterações com `*`. Novas linhas seguem o formato da primeira quebra do arquivo (LF ou CRLF).

Use **Fn + Esc** para sair. Se houver alterações, escolha **Salvar**, **Descartar** ou **Continuar editando**. Se o salvamento falhar, o editor mantém o texto para uma nova tentativa. Se o cartão sair durante a gravação, reinsira o mesmo cartão antes de tentar salvar novamente.

O Chorinho confere a cópia temporária antes de substituir o arquivo. Se a gravação for interrompida e o arquivo original desaparecer da lista, a cópia `nome.ext.chorinho.bak` contém a versão anterior. Para nomes longos, ela usa o padrão `chorinho-edicao-*.bak`. Se a sessão já tiver sido encerrada, confira a cópia e renomeie-a para o nome original pelo explorador.

## Prévia de arquivos

Pressione Enter no arquivo para ver nome e tamanho. Pressione Enter novamente para abrir a prévia quando disponível. Esc ou Backspace retorna aos detalhes e depois à lista. A prévia é somente leitura.

- **Texto UTF-8** — TXT, Markdown, LOG, CSV, TSV, JSON, XML, HTML, CSS, INI, CFG, CONF, YAML, TOML, SVG e código C/C++, Arduino, Python, JS, TS, Lua, Shell e SQL. A tela mostra o texto original sem executar código ou renderizar marcação. Use as setas para avançar ou voltar. A prévia exibe até 256 páginas de sete linhas, com quebra automática. A fonte limita os caracteres visíveis.
- **Imagens** — JPG/JPEG, PNG e BMP de até 2 MiB, conforme suporte do M5GFX e memória disponível. A imagem é ajustada à área de 224 × 96 pixels. BMP aceita até 1.024 × 2.048 pixels.
- **Demais formatos** — nome e tamanho sem prévia.

## Memória interna

Caminho: **Arquivo → Interno**.

A tela mostra o espaço total, usado e livre do sistema de arquivos SPIFFS em unidades decimais (kB, MB, GB e TB) e a barra com o percentual usado. Enter atualiza os dados. Esc ou Backspace retorna a Arquivo. O cálculo exclui o firmware, a NVS e as demais áreas reservadas. A capacidade útil pode ser menor que a partição de 1,57 MB devido aos metadados do sistema de arquivos.

Se o SPIFFS não puder ser montado, a tela informa a capacidade da partição quando disponível e sinaliza a ausência de dados de uso. A consulta não formata a memória.
