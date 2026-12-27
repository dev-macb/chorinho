# Plano do módulo Wi-Fi

Buscar redes, ver detalhes, conectar e desconectar. Cobre o [RF13 e o RF14](requisitos.md#requisitos-funcionais) e substitui o aviso "Em desenvolvimento" de **Módulos → Wi-Fi**.

**Situação:** código e documentação prontos. O firmware compila e os testes nativos passam. Falta executar o [roteiro de Wi-Fi](../desenvolvimento/testes.md#wi-fi) na placa e preencher as medidas de memória. Branch `feature/modulo-wifi`, a partir de `dev`.

## Escopo

| Entra | Fica para depois |
|---|---|
| Busca com nome, sinal, canal e autenticação | Hora automática pela internet |
| Conexão a redes abertas, WPA2 e WPA3 pessoais | Arquivos do cartão pelo navegador |
| Endereço IP, sinal e desconexão | Gráfico de uso dos canais |
| Lembrar uma rede, somente quando o usuário pedir | Wi-Fi nos apps Lua |

Também ficam fora redes ocultas, WEP, WPA original, redes corporativas (com usuário), portais de login, IP fixo e ponto de acesso. As redes não compatíveis aparecem na lista, com o motivo nos detalhes. Interferência e captura de tráfego continuam [fora do projeto](README.md#fora-do-escopo-inicial).

## Decisões

| Tema | Decisão | Motivo |
|---|---|---|
| Entrada | **Módulos → Wi-Fi** abre a tela direto, sem submenu | Há uma só função. `Destino::Wifi` já existe e o menu não muda |
| Rádio desligado | A busca liga o Wi-Fi e devolve o estado anterior ao terminar | Igual à busca BLE. A preferência salva não muda |
| Sair conectado | A conexão continua e o rádio fica ligado até desconectar ou reiniciar | Sair da tela não deve derrubar a rede |
| Desligar em Conectividade | Encerra a conexão | A opção do usuário prevalece |
| Conexão automática | Não existe, nem com rede lembrada | Mantém a regra de que ligar o rádio não inicia conexão |
| Queda da rede | Mostra "Conexão perdida" e espera o usuário | Evita tentativas sem fim, que gastam bateria |
| Biblioteca | `WiFi` do Arduino-ESP32, já usada no firmware | Nenhuma dependência nova |

### Senha

- Fica na RAM só durante a tentativa. O campo e as cópias do firmware são apagados em seguida. O driver mantém a própria cópia enquanto o rádio estiver ligado.
- Aparece oculta ao digitar. `Tab` mostra ou oculta.
- Nunca vai para a serial, para o `chorinho.json` nem para os apps.
- Depois de conectar, a tela pergunta **Lembrar esta rede?**, com **Cancelar** selecionado. Redes abertas não têm senha para lembrar, então não há pergunta.
- Aceitar grava uma única rede na NVS, espaço `chorinho`, chave própria fora de `perfil`. Assim ela não é exportada para o cartão, e **Restaurar padrões** a apaga.
- A senha lembrada não é cifrada. Quem copiar a flash consegue lê-la, inclusive no arquivo de [backup](../desenvolvimento/recuperacao.md). O manual deve avisar.
- **Esquecer rede lembrada** fica no fim da lista de redes, para funcionar também longe da rede. Apaga nome e senha, mas a NVS pode manter vestígios até reutilizar o espaço.

## Telas

```mermaid
flowchart LR
    A[Buscando] --> B[Redes]
    B -->|Enter| C[Detalhes]
    C -->|aberta ou lembrada| E[Conectando]
    C -->|com senha| D[Senha]
    D --> E
    E -->|falha| C
    E -->|sucesso| F[Conexão]
    F -->|desconectar| B
```

| Tela | Conteúdo |
|---|---|
| Redes | **Nova busca**, até 32 redes, da mais forte à mais fraca, com o sinal à direita, e **Esquecer rede lembrada** |
| Detalhes | Nome, sinal, canal, autenticação e, se houver, o motivo de não ser compatível |
| Senha | Campo de 8 a 63 caracteres |
| Conectando | Indicador de espera. Esc cancela |
| Conexão | Nome, IP, sinal, **Buscar redes** e **Desconectar** |

Com uma rede conectada, o módulo abre direto em **Conexão**.

| Falha | Mensagem |
|---|---|
| Autenticação recusada | "Senha recusada", com volta ao campo vazio |
| Rede sumiu | "Rede não encontrada" |
| Sem resposta em 20 s | "Tempo esgotado" |
| Conectou e não recebeu IP | "A rede não forneceu IP" |
| Rádio ou memória | "Falha ao ligar o Wi-Fi" |

O ESP32 nem sempre distingue senha errada de sinal ruim. A tradução dos códigos precisa ser conferida na placa.

## Arquitetura

| Arquivo | Papel |
|---|---|
| `include/core/conectividade/RedeWifi.h` | Regras puras: ordem e limite da lista, nomes, autenticação, validação da senha, etapas e prazos da conexão |
| `include/core/conectividade/FluxoWifi.h` | Navegação entre as telas, testável com serviços simulados |
| `include/core/interface/Utf8.h` | Validação de UTF-8, antes restrita aos apps, e texto legível |
| `src/services/conectividade/BuscaWifi.*` | Busca assíncrona e posse temporária do rádio |
| `src/services/conectividade/ConexaoWifi.*` | Conexão, desconexão e eventos do driver |
| `src/services/conectividade/RedeSalva.*` | Lê, grava e apaga a rede lembrada na NVS |
| `src/ui/telas/wifi/RedesWifi.*` | Desenho, teclado e ligação do fluxo aos serviços |
| `src/app/Telas.cpp` | Registro, entrada direta no campo de senha e interrupções |

- A busca e a conexão não bloqueiam o `loop()`. Os eventos do driver chegam em outra tarefa e entram em uma fila. O `loop()` lê e decide.
- Os eventos do driver não informam a tentativa a que pertencem. Depois de cancelar, uma tentativa nova espera a confirmação do driver ou um prazo de 2 s.
- O nome da rede tem até 32 bytes arbitrários. A conexão usa os bytes originais. A tela usa `Utf8::legivel`, que troca controles e UTF-8 inválido por `?`.
- Pontos com o mesmo nome e a mesma autenticação aparecem uma vez, com o sinal mais forte.
- `CampoTexto` ganha um modo oculto. A tecla `` ` `` é o Esc do aparelho e não pode ser digitada, o que precisa constar no manual.

| Interrupção | Busca | Digitação da senha | Conexão |
|---|---|---|---|
| Bloqueio | Continua sem desenhar | Apaga a senha e volta aos detalhes | Continua |
| Aviso do relógio | Continua sem desenhar | Mantém o texto | Continua |
| Tela apagada | Continua | Mantém o texto | Continua |

## Estágios

Cada estágio compila sozinho, vira um commit e só é marcado depois da validação indicada.

### W1 — Regras

- [x] `RedeWifi.h` e a suíte `test_wifi`, incluída no `test_ignore` do ambiente `cardputer`.
- [x] Casos: lista vazia, 32 redes ou mais, nomes repetidos, vazios e com bytes inválidos, senhas de 7, 8, 63 e 64 caracteres, evento atrasado, cancelamento e prazo.

**Validação:** testes nativos e verificação de camadas.

### W2 — Busca e detalhes

- [x] Busca assíncrona, com cancelamento e restauração do rádio.
- [x] Tradução dos códigos de autenticação do SDK para `Wifi::Autenticacao`.
- [x] Telas Redes e Detalhes, registro em `Telas.cpp` e continuidade durante o bloqueio.

**Validação na placa:** buscar com o rádio ligado e desligado, cancelar, bloquear durante a busca e repetir 20 vezes sem queda contínua do heap.

### W3 — Conexão

- [x] Campo de senha oculto, conexão, falhas, IP e desconexão.
- [x] Tradução dos motivos de desconexão do SDK para `Wifi::Falha`.
- [x] Integração com **Configurações → Conectividade**.

**Validação na placa:** rede aberta, WPA2 e, se houver, WPA3. Senha errada, roteador desligado, cancelamento, sair e voltar conectado, e queda da rede. Conferir que a senha não aparece na serial.

### W4 — Lembrar rede

- [x] Pergunta após conectar, uso da senha salva e **Esquecer rede lembrada**.
- [x] Se a senha salva for recusada, pedir outra sem apagar a anterior até a nova funcionar.

**Validação na placa:** lembrar, reiniciar e conectar sem digitar. Esquecer. Restaurar padrões. Exportar o perfil e conferir que ele não contém a rede.

### W5 — Documentação e fechamento

- [x] Páginas `docs/manual/wifi.md` e `docs/modulos/radios.md`, mapa do menu, persistência, concorrência e tabela de interrupções.
- [x] Situação do RF13 e do RF14 e roteiro de testes.
- [x] Medida da flash.
- [ ] Validação do W2, do W3 e do W4 na placa.
- [ ] Medidas de heap preenchidas abaixo.

### Revisão — Testes no computador

- [x] Navegação das telas em `Wifi::Fluxo` e reação às quedas em `Wifi::Conexao`, fora dos arquivos que dependem da placa.
- [x] Suíte `test_fluxo_wifi`, com senha errada, cancelamento, troca de rede, queda, rede lembrada e bloqueio.

## Limites e medidas

A referência da flash é o build do W1 (`1be6d6d`), sem telas nem serviços novos: 2.233.901 bytes. O W4 (`6727539`) ocupa 2.250.177 bytes, um acréscimo de 16.276. A RAM estática passou de 115.016 para 115.296 bytes. O heap usado pelo driver só pode ser medido na placa.

| Medida | Meta | Referência | Com o módulo |
|---|---|---|---|
| Flash | Até 80% da partição | 66,8% | 67,3% no W4 |
| Heap livre no menu, conectado | A definir com a referência | | |
| App Lua aberto, conectado | Abre ou avisa que falta memória | | |
| Teclado e busca BLE, conectado | Funcionam ou avisam a falha | | |
| 20 buscas e 20 conexões | Sem queda contínua do heap | | |

## Riscos

| Risco | Como tratar |
|---|---|
| Wi-Fi conectado deixa pouca RAM para apps e Bluetooth | Medir com o roteiro na placa. Se faltar, avisar para desconectar, sem derrubar a rede sozinho |
| Wi-Fi e Bluetooth dividem a antena | Manter a economia de energia padrão do Wi-Fi, exigida no uso conjunto. O uso simultâneo não é requisito do MVP |
| O Arduino repete a primeira tentativa que falha desde o boot, mesmo com a reconexão desligada | Ignorar só essa primeira falha. Testar senha errada logo após o boot e de novo em seguida |
| O SDK grava credenciais por conta própria | Manter `WiFi.persistent(false)` antes de ligar o rádio e conferir após reiniciar |
