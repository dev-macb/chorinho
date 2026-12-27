# Módulo Apps

O Chorinho descobre e executa apps Lua copiados para `/apps` no microSD. O [manual](../manual/apps.md) cobre a instalação e a operação. O [guia de desenvolvimento](../apps/README.md) define o formato do pacote e a API pública.

## Componentes

| Local | Responsabilidade |
|---|---|
| [`include/core/apps`](../../include/core/apps) | Validação do manifesto e da configuração, classificação e ordenação do catálogo. `CicloApp` controla teclas, pausas e tempo do app aberto |
| [`AppsSD`](../../src/services/apps/AppsSD.cpp) | Acesso a arquivos do app, atualização do catálogo, gravação da configuração e remoção protegida |
| [`MotorLua`](../../src/services/apps/MotorLua.cpp) | Estado Lua, alocador limitado, bibliotecas disponíveis, chamada protegida e prazo de execução |
| [`ApiLua`](../../src/services/apps/ApiLua.cpp) e [`SalvosLua`](../../src/services/apps/SalvosLua.cpp) | Funções expostas à Lua, carregamento de módulos e conversão entre tabelas e JSON |
| [`ui/telas/apps`](../../src/ui/telas/apps) | Telas Instalados e Gerenciar, controlador do app e quadro com paleta |

## Execução e armazenamento

**Instalados** e **Gerenciar** reservam o volume com `Cartao::Uso::Apps`. As tarefas de cartão montam e leem o catálogo, abrem o código principal, atualizam a configuração, gravam o estado e removem pastas. A interface consome a publicação de `TarefaSD` antes de mudar a tela ou liberar o volume.

Os callbacks Lua rodam no `loop()` em primeiro plano. `ExecucaoApp` traduz os estados do teclado e encaminha desenho, tempo e som ao app. `QuadroApp` desenha em um sprite de 4 bits e envia o quadro para a área de conteúdo. Durante a abertura, `require` lê módulos pequenos na própria sessão. O buffer de leitura é temporário e fica fora do limite de memória da VM. Depois da abertura, `require` usa os resultados cacheados.

Um bloqueio, um aviso ou o apagamento da tela para o canal `Som::Canal::Apps`, congela o tempo e chama `pausar()`. Na volta ao primeiro plano, o firmware sincroniza as teclas e chama `retomar()` e `desenhar()`. O encerramento normal permite a última solicitação de gravação. A fila usa a cópia mais recente ainda pendente e publica falhas na interface.

`ArquivoSeguro` usa a mesma troca por `.tmp` e `.bak` na configuração global e nos dados por app. A [persistência](../arquitetura/persistencia.md#configuração-e-dados-dos-apps) descreve como recuperar a última cópia. A remoção valida o ID da pasta e o volume, verifica a profundidade antes de excluir e deixa `manifesto.json` para o fim da operação. Assim, uma remoção parcial pode ser identificada e repetida.

## Verificação e medidas

| Item | Limite ou resultado |
|---|---|
| Flash no build padrão após o A5 | 2.220.157 de 3.342.336 bytes da partição, ou 66,4% |
| Quadro do app | 13.680 bytes para 240 × 114 pixels em 4 bits, mais a paleta |
| Memória do motor Lua | Limite configurado de 64 KiB no Cardputer |
| Pilha do `loop()` | Reserva configurada de 16 KiB |
| Ventura 0.2.0 | Regras, 200 rolagens e integração com a API verificadas no computador |

Heap, pilha livre, taxa de quadros, Bluetooth ligado e comportamento da remoção física do cartão ainda precisam ser medidos na placa. O [registro do A0](../projeto/viabilidade-lua.md) contém as medidas da compilação de referência, e o [roteiro de apps na placa](../desenvolvimento/testes.md#apps-lua) cobre a integração de ponta a ponta.
