# Testes e validação

Compilar e passar nos testes não comprova o funcionamento no dispositivo. Uma mudança que toca o hardware precisa das duas etapas.

## Testes automatizados

As suítes em `tests/native/` usam Unity e rodam no computador, no ambiente `native` do PlatformIO. Cobrem o `core`, o formato do perfil e o decodificador de MP3. Não comprovam o funcionamento do hardware.

| Suíte | Cobertura |
|---|---|
| `test_abertura` | Abertura, bloqueio, notificações e cenas |
| `test_ajustes` | Brilho, volume, inatividade, bateria, carga e rádios |
| `test_apps` | Manifesto, configuração, catálogo, teclas e pausas do app, motor Lua, API 1 e recuperação dos dados salvos |
| `test_infravermelho` | Grade, formulário, emissor, protocolos, perfis `.ir` e TV-B-Gone |
| `test_navegacao` | Menus, explorador, cartão, áudio, gravador, teclado, diagnóstico, perfil, layout e métricas |
| `test_tempo` | Alarmes, soneca, contagens, Pomodoro e migração dos ajustes |
| `test_ventura` | Regras, rolagens, memória, dados salvos e uso da API do firmware com periféricos simulados |
| `test_chaveiro` | Escala, contorno, formatos, chaves longas, limite dos dados salvos e uso da API do firmware |
| `test_fluxo_wifi` | Telas do Wi-Fi do começo ao fim, com rádio, NVS e campo de senha simulados |
| `test_wifi` | Lista de redes, nomes, senha, rede lembrada, etapas, prazos e quedas da conexão |

`tests/native/comum` reúne o apoio às suítes que abrem um app de `exemplos/apps`.

| Ferramenta em `tools/` | Função |
|---|---|
| `backup.py` | Cópia e verificação da flash |
| `metricas_ui.py` | Resumo do desempenho da interface |
| `verificar_camadas.py` | Dependências entre camadas |

Os testes Python em `tests/python/` exercitam essas ferramentas sem precisar da placa.

## Conferência rápida

Depois de uma gravação, confira ao menos:

1. **Boot.** Banner, animação e menu, sem cartão inserido. A serial informa a versão e as dimensões da tela.
2. **Navegação.** Passagem circular nos dois sentidos, acentos dos nomes e retorno de cada categoria com a seleção preservada.
3. **Brilho.** Sem USB, salve 40%, reinicie e confira. Ajuste para 60%, cancele e confirme a volta a 40%.
4. **Volume.** Salve 20%, reinicie e confira. Reduza até 0%, confirme o silêncio e cancele. O volume volta a 20% sem alterar o brilho.
5. **Rádios.** Ligue só o Wi-Fi, reinicie e confira os dois estados. Repita com o Bluetooth, com ambos e com nenhum.
6. **Interrupções.** Bloqueie durante áudio, gravação e teclado e confira a [tabela de efeitos](../arquitetura/ciclo-principal.md#efeito-das-interrupções).

## Validação na placa

Roteiro de integração do MVP.

| Teste | Resultado esperado |
|---|---|
| Boot sem SD | Menu operante, ausência sinalizada |
| Boot com SD | Menu operante e montagem ao abrir o recurso que usa o cartão |
| Navegação | Foco correto, texto legível, retorno |
| Configurações | Valor aplicado e persistido após reinício |
| Arquivos de teste | Criar/navegar/copiar/mover/renomear/excluir |
| SD indisponível/removido | Falha tratada e nova tentativa |
| Wi-Fi próprio | Executar o roteiro abaixo |
| BLE autorizado | Descobrir, exibir detalhes e cancelar |
| Repouso | Medir a corrente com a tela ligada e apagada sob a mesma carga de trabalho. Confirmar áudio, captura, SD, HID, BLE, IR e alarmes após ciclos de apagar e acordar. |
| Bateria | Comparar a tensão e o percentual no diagnóstico e em Energia. Conferir estabilidade com brilho e áudio em uso. Conectar USB de dados e conferir que o aviso de bateria baixa permanece até o nível de recuperação, mesmo com USB ativo ou indício de carga. |
| IR | Roteiro de infravermelho, abaixo |
| Áudio | Teste curto com volume adequado |
| USB | Serial CDC e teclado físico HID |
| Transferências USB | Copiar nos dois sentidos, ejetar no computador e reabrir o cartão no explorador. Repetir com encerramento por Esc e Enter |
| Interrupções | Conferir a tabela de efeitos do bloqueio, dos avisos e da tela apagada |
| Apps Lua | Executar o roteiro abaixo |
| Uso repetido | Alternar ferramentas e observar heap mínimo/estabilidade |
| Reiniciar | Menu e configurações recuperados |

### Apps Lua

Use o firmware padrão `cardputer`, uma cópia de teste dos apps e um cartão com backup. Registre a versão do firmware, o estado do Bluetooth e o que foi observado em cada caso. O ambiente `cardputer_lua` serve ao [ensaio A0](../projeto/viabilidade-lua.md) e tem um roteiro próprio.

- [ ] Entrar em **Instalados** e em **Gerenciar → Projetos** sem cartão, com cartão vazio, com 1 e 5 apps e com mais de 32 pastas. Conferir o aviso de limite e a nova tentativa após inserir o cartão.
- [x] Instalar `ola` e `ventura` pelo USB conforme o [manual](../manual/apps.md#instalar-o-ventura) e ejetar o cartão. O operador confirmou o funcionamento dos apps na placa.
- [ ] Alterar uma cópia de `principal.lua` no computador e verificar a alteração na próxima abertura.
- [ ] Entre apps válidos, incluir cópias com `api` incompatível, manifesto inválido ou ausente, ID diferente da pasta e `principal.lua` ausente. Conferir o motivo em **Gerenciar → Projetos** e a filtragem em **Instalados**.
- [ ] No app `ola`, contar, sair com Esc e reabrir. Conferir o valor guardado. No Ventura, lançar uma e seis moedas e conferir se o lado que fica visível corresponde ao resultado.
- [ ] No Ventura, mudar a quantidade e o tipo de dado, rolar, sair com Esc e reiniciar. Conferir as escolhas e os recordes restaurados. Alternar **Som dos apps**, **Ocultar** e **Mostrar** e verificar a persistência após reinício.
- [ ] Durante uma rolagem, testar G0, aviso do relógio e inatividade. Conferir a parada do som, a retomada da animação e o consumo da tecla usada para acordar ou fechar o aviso.
- [ ] No Chaveiro, usar **Ajustar tela** com uma moeda de 10 centavos e medir três vezes uma chave própria de código conhecido. Conferir se a moldura deixa o ombro chegar à linha laranja, se as três leituras coincidem e se a chave salva volta após reiniciar.
- [ ] Em cópias de teste, provocar erro de sintaxe, laço infinito e alocação acima do limite. Conferir a mensagem, o retorno à lista e a abertura de outro app depois de cada falha.
- [ ] Remover o cartão durante leitura do catálogo, com a lista aberta e durante a gravação de estado. Verificar o aviso, reinserir o cartão, atualizar a lista e conferir os dados que puderam ser recuperados.
- [ ] Com recordes no Ventura, cancelar e depois confirmar **Apagar dados**. Conferir que o jogo abre com os padrões, que os dados de outro app continuam e que repetir a ação informa que não há dados salvos.
- [ ] Cancelar e depois confirmar a remoção de cópias válidas e inválidas com nomes de pasta permitidos. Verificar subpastas, arquivo somente leitura, dados salvos e foco no item vizinho. Conferir que os arquivos fora da pasta do app foram preservados.
- [ ] Alternar entre apps, Explorador, Gravador, Reprodutor e Transferências USB. Repetir com Bluetooth ligado e desligado e observar heap livre, pilha e resposta da interface. Rodar as 50 aberturas e saídas previstas no plano.

Todas as suítes nativas, inclusive `test_chaveiro`, passaram na [execução do CI](https://github.com/dev-macb/chorinho/actions/runs/52033423496) do merge na `dev` (`7a61ddf`).

#### Registro da bancada

| Etapa | Resultado observado |
|---|---|
| Firmware padrão via COM3 | Gravação concluída com verificação de integridade pelo esptool. Build com as alterações A1 a A6 sobre `d56b174` |
| Instalação por USB | Ventura 0.1.0, Olá e cópias de teste transferidos para `/apps`. Os 23 arquivos foram comparados com a origem antes da ejeção |
| Uso dos apps | Testado na placa e aprovado pelo operador |
| Dados salvos e gerenciamento | A confirmação da bancada foi geral. O resultado de cada cenário está sem registro individual |

O A6 foi encerrado com a confirmação de uso na placa. A bancada usou o Ventura 0.1.0. Os itens abertos acima ficam disponíveis para regressão, incluindo os cenários do Ventura 0.2.0.

### Wi-Fi

Use somente redes próprias ou autorizadas. Um celular em modo roteador ajuda a testar rede aberta, troca de senha e queda. A suíte `test_fluxo_wifi` cobre a navegação, mas simula as respostas do rádio. Este roteiro confere o que só a placa mostra: driver, eventos reais, tela, teclado, NVS e memória. Digite a senha só no aparelho e não a anote aqui. Registre a versão do firmware e as mensagens observadas.

Busca:

- [ ] Buscar com o Wi-Fi desligado e ligado em **Conectividade**. Conferir a ordem por sinal, os detalhes e que o estado do rádio volta ao anterior.
- [ ] Cancelar com Esc logo no início e no meio da busca e buscar de novo em seguida.
- [ ] Durante a busca, testar G0, aviso do relógio e tela apagada. Conferir o resultado ao voltar.

Conexão:

- [ ] Logo após ligar o aparelho, errar a senha duas vezes seguidas. A biblioteca repete sozinha a primeira tentativa que falha, então a primeira resposta pode demorar mais. Conferir **Senha recusada** nas duas.
- [ ] Conectar a uma rede WPA2, a uma aberta e, se houver, a uma WPA3. Conferir nome, IP e sinal.
- [ ] Digitar uma senha de 7 caracteres, alternar **Tab** e mover o cursor com Fn e as setas. Bloquear durante a digitação e conferir que o campo volta vazio.
- [ ] Cancelar uma tentativa e iniciar outra logo depois.
- [ ] Desligar o roteador antes de conectar e durante a conexão. Conferir a mensagem e que o aparelho não tenta de novo sozinho.
- [ ] Sair da tela, bloquear, apagar a tela e voltar com a rede ainda conectada. Desconectar.
- [ ] Desligar o Wi-Fi em **Conectividade** com a rede conectada. Conferir que ele continua desligado.
- [ ] Acompanhar a serial em uma falha e em uma conexão e conferir que a senha não aparece.

Rede lembrada:

- [ ] Recusar a pergunta e conferir que nada foi lembrado. Aceitar, reiniciar e conectar sem digitar.
- [ ] Trocar a senha no roteador e conectar pela rede lembrada. Conferir o pedido da nova senha e que a antiga só muda ao aceitar.
- [ ] Lembrar outra rede e conferir a substituição.
- [ ] Esquecer pela última linha da lista, com a rede ao alcance e fora dele.
- [ ] Exportar o perfil e conferir que `chorinho.json` não contém a rede. Usar **Restaurar padrões** e conferir que ela sumiu.

Memória, com os valores de **Configurações → Sobre** anotados na [tabela do plano](../projeto/modulo-wifi.md#limites-e-medidas):

- [ ] Anotar o heap livre no menu com o Wi-Fi desligado e com a rede conectada.
- [ ] Com a rede conectada, abrir um app Lua, a busca BLE e o teclado Bluetooth.
- [ ] Fazer 20 buscas e 20 conexões e comparar o heap.

### Infravermelho

- [ ] No Cardputer v1.1, conferir a ordem das quatro entradas do Infravermelho e a volta de cada uma com Esc. Em **Controles**, abrir TV, Som e Ar-condicionado sem cartão, com a pasta vazia e com os perfis de `exemplos/infravermelho`. Conferir foco azul, rótulos legíveis e botões ausentes em cinza. Pressionar Enter nesses botões e verificar que o emissor fica inativo.
- [ ] Usar **Atualizar lista** após trocar os arquivos no cartão. Conferir o foco do último perfil, o nome do perfil no cabeçalho e o cancelamento de um envio em andamento com Esc.
- [ ] Em **Enviar código**, alternar entre NEC e NEC estendido, digitar com o teclado físico e conferir que valores inválidos bloqueiam o envio. Conferir Cancelar como seleção inicial e Esc preservando os campos.
- [ ] Confirmar um comando NEC conhecido em aparelho próprio. Observar **Enviando…** e **Enviado**, verificar a reação do aparelho e registrar firmware, modelo, variante NEC, endereço, comando e efeito observado.
- [ ] Sem USB, conferir que o LED acende em azul durante o envio e apaga no fim ou ao cancelar.
- [ ] Repetir o envio com o indicador RGB verde ativo e conferir que o indicador e o IR continuam funcionando.
- [ ] Em bancada, conferir que cancelar interrompe um quadro ainda ativo e que um novo envio funciona em seguida. Com falha de inicialização induzida em bancada, conferir boot normal, indicação de indisponibilidade e envio bloqueado.
- [ ] Conferir no aparelho próprio os comandos de um perfil de TV, de som e de ar-condicionado. Incluir um sinal com mais de 95 durações, que usa a memória dos canais 4 a 7, e um Sony, que muda a portadora para 40 kHz.

Os testes automatizados passaram na [execução do CI](https://github.com/dev-macb/chorinho/actions/runs/52033423496). A validação física permanece pendente.

### TV-B-Gone no Cardputer

1. Abra **Módulos → Infravermelho → TV-B-Gone** e confira as duas regiões. Abra a confirmação e pressione **Enter** com **Cancelar** selecionado. Confira que a sequência não inicia.
2. Escolha a região da sua TV, aponte o Cardputer para ela e confirme **Iniciar**. Confira a contagem de códigos e pressione **Esc** quando a TV responder. Verifique que a contagem para e que a tela indica o cancelamento.
3. Repita o início e interrompa por bloqueio, aviso e apagamento da tela. Ao voltar, confira o cancelamento. Deixe uma sequência terminar com o emissor apontado para longe da TV e confira o total.
4. Volte a **Controles** e envie um comando conhecido para verificar que o emissor continua operando após o TV-B-Gone.

#### Registro da bancada

Em 2026-12-26, o firmware padrão da `dev` (`8e78c2d` com as alterações locais de infravermelho) foi gravado pela COM3. O esptool verificou a integridade da gravação e enviou o comando de reinício. SHA-256 de `firmware.bin` — `f18d803a85a2c6b7d77115f1195adc0c58d772c79a00422eae0481bde77954c9`.

| Etapa | Resultado observado |
|---|---|
| Instalação dos perfis | Foram copiados 21 arquivos para `/infravermelho` no microSD (5 de TV, 8 de som e 8 de ar-condicionado). Os 21 hashes SHA-256 corresponderam aos originais. O operador confirmou que os perfis apareceram no Cardputer. |
| TV-B-Gone | Testado no Cardputer e aprovado pelo operador. |
| Controles após TV-B-Gone | O operador enviou um comando pelo menu **Controles** após usar o TV-B-Gone e confirmou que funcionou. |

A região, o modelo da TV, o comando testado e os cenários de cancelamento e conclusão ficaram sem registro individual.
