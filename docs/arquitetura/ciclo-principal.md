# Ciclo principal

## Inicialização

`setup()`, em [main.cpp](../../src/main.cpp), executa nesta ordem:

1. `M5Cardputer.begin` com o teclado ativo e a rotação da tela.
2. Serial a 115200 baud e registro do teclado HID.
3. `Config::iniciar` lê o perfil da NVS. Um perfil ausente ou inválido resulta nos padrões.
4. `Ajustes::iniciar` aplica brilho e volume.
5. `Conectividade::iniciar` reaplica o estado salvo de cada rádio.
6. `Infravermelho::iniciar` configura o RMT.

Os passos 4 e 5 dependem do perfil lido no passo 3. Falhas de NVS, rádio e IR são registradas na serial e não impedem o boot. O cartão SD não é montado na inicialização.

A abertura roda dentro do `loop()` e calcula a etapa pelo tempo decorrido, sem esperas bloqueantes. Ela dura 2.960 ms: 760 ms de banner, com uma inversão de cores de 130 ms, e duas voltas do cachorro de 1.100 ms cada. Nesse período só a medição de carga é atualizada. Ao terminar, `Aplicacao::iniciar` carrega a inatividade e os alarmes e abre o menu ou o bloqueio, conforme `iniciarBloqueado`.

## Ordem de cada passagem

Cada passagem do `loop()` atualiza o M5Cardputer, chama `Aplicacao::atualizar` e espera 5 ms. A espera sobe para 20 ms com a tela apagada, desde que não haja teclado HID, microfone, áudio ou envio IR ativos.

`EventosGlobais::atualizar` sempre roda primeiro:

1. Atualiza contagens e alarmes.
2. Mede a carga, informando quais atividades consomem energia.
3. Toca o aviso pendente, se o microfone estiver livre.
4. Decide se a tela apaga, acorda ou ignora a tecla.
5. Atualiza o bloqueio e, se houver, o aviso visível.

O resultado define o que o restante do ciclo pode fazer:

```mermaid
flowchart TD
    A["Relógio, carga e inatividade"] --> B{"Resultado"}
    B -->|Menu| C["Atualiza a ferramenta aberta,<br/>lê o teclado e trata a ação"]
    B -->|SegundoPlano| D["Atualiza as ferramentas<br/>sem desenhar"]
    B -->|Consumido| E["Encerra o ciclo"]
    B -->|Restaurar| F["Recompõe a tela<br/>e sincroniza a tecla"]
```

| Resultado | Quando ocorre |
|---|---|
| `Menu` | Uso normal |
| `SegundoPlano` | Tela apagada fora do bloqueio ou aviso do relógio visível |
| `Consumido` | Bloqueio ativo, tecla do desbloqueio ainda pressionada ou tela apagada durante o bloqueio |
| `Restaurar` | Saída do bloqueio, fim de um aviso ou tela reacesa |

Os avisos do relógio têm prioridade sobre o bloqueio, e o bloqueio tem prioridade sobre o menu. Um aviso sobre o bloqueio preserva a posição da animação e impede que G0 libere o menu. Com a tela apagada, a primeira tecla só reacende o painel e é ignorada até ser solta.

## Efeito das interrupções

| Atividade | Entrada no bloqueio | Aviso do relógio | Tela apagada |
|---|---|---|---|
| Áudio | Pausa | Continua, com o tom do aviso | Continua |
| Gravação | Encerra e salva | Continua, com aviso sem som | Continua |
| Teclado USB | Fecha | Pausa o envio | Continua conectado |
| Teclado Bluetooth | Suspende se conectado, senão fecha | Pausa o envio | Continua conectado |
| Busca BLE | Continua sem desenhar | Continua sem desenhar | Continua |
| Envio IR | Cancela | Continua | Continua |
| Simulação de script | Para | Continua | Continua |
| Tarefa do SD | Continua. O resultado é consumido ao voltar | Continua | Continua |
| Transferências USB | Continua | Continua | Continua |

## Entrada e navegação

`lerTeclado` converte o estado físico em uma `Menu::Acao`. Uma ação só é tratada quando difere da anterior, portanto manter a tecla pressionada não repete o comando no menu. As letras de atalho só valem quando são a única tecla pressionada. `Z`, `R` e `C` dependem do Relógio aberto, e `1` a `5`, do carrossel.

`Menu::Estado` guarda a navegação em uma pilha de três níveis: carrossel, submenu e os submenus USB e Bluetooth. Cada nível mantém a própria seleção, o que preserva o foco ao voltar.

A ação segue para a primeira ferramenta aberta, nesta ordem: Relógio, Gravador, Diagnóstico, Enumeração BLE, Transferências, Explorador e Configurações. Sem ferramenta aberta, ela age sobre o menu.

Três fluxos leem o teclado diretamente, porque precisam de caracteres ou de teclas simultâneas: teclado HID, editor de nomes do explorador e infravermelho. Ao sair deles, a ação anterior é sincronizada para que a mesma tecla não acione o menu.

## Contrato informal das telas

Ainda não existe um registro de telas. Cada uma expõe funções em seu namespace, e `Aplicacao.cpp` as chama em sequência:

| Função | Papel |
|---|---|
| `abrir()`, `aberto()` ou `aberta()` | Entrada e consulta do estado |
| `tratar(Acao)` | Processa a ação. `true` pede o redesenho completo |
| `atualizar()` ou `verificar(visivel)` | Trabalho periódico. Com `visivel` falso, não pode desenhar |
| `desenhar()` | Desenho completo da área de conteúdo |

A navegação identifica destinos pela posição no menu, por exemplo `categoria() == 2 && linha() == 3`. Ao mudar a ordem de um item, revise os métodos `...Selecionado()` de [MenuPrincipal.h](../../include/core/interface/MenuPrincipal.h) e a tabela `submenus` de `Icones.h`.
