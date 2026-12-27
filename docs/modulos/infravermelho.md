# Infravermelho

O módulo transmite códigos digitados e comandos de perfis do cartão. A placa não tem receptor.

| Arquivo | Responsabilidade |
|---|---|
| [Infravermelho.h](../../include/core/conectividade/Infravermelho.h) | Formulário, validação hexadecimal, codificador e estado do emissor |
| [OndaIR.h](../../include/core/conectividade/OndaIR.h) | Sequência de pulsos e codificação de NEC, Samsung32 e SIRC |
| [PerfilIR.h](../../include/core/conectividade/PerfilIR.h) | Leitura de arquivos `.ir`, botões e catálogo |
| [PerfisIR.cpp](../../src/services/conectividade/PerfisIR.cpp) | Listagem e abertura dos perfis no cartão |
| [Infravermelho.cpp do serviço](../../src/services/conectividade/Infravermelho.cpp) | Configuração do RMT, envio e consulta de conclusão |
| [Infravermelho.cpp da tela](../../src/ui/telas/infravermelho/Infravermelho.cpp) | Perfis, grades, comandos, formulário e confirmação |

## Quadro NEC

A portadora de 38 kHz tem 33% de ciclo ativo. O quadro tem 34 pares de marca e espaço:

| Trecho | Marca | Espaço |
|---|---|---|
| Início | 9.000 µs | 4.500 µs |
| Bit 0 | 560 µs | 560 µs |
| Bit 1 | 560 µs | 1.690 µs |
| Fim | 560 µs | Nenhum |

Os 32 bits seguem do menos significativo ao mais significativo, em quatro bytes:

| Byte | NEC | NEC estendido |
|---|---|---|
| 1 | Endereço | Parte baixa do endereço |
| 2 | Complemento do endereço | Parte alta do endereço |
| 3 | Comando | Comando |
| 4 | Complemento do comando | Complemento do comando |

O usuário informa só o endereço e o comando. No NEC clássico, o quadro dura cerca de 68 ms. O código de repetição do protocolo não é enviado.

## Perfis

`LeitorPerfil` recebe o arquivo em blocos e guarda só o que a tela usa. Para TV e som, `identificar` associa os nomes mais comuns aos botões, e vale a primeira opção transmissível. Para o ar-condicionado, guarda os comandos na ordem do arquivo.

| Limite | Valor |
|---|---|
| Arquivo | 256 KiB |
| Comandos de ar-condicionado | 40 |
| Durações por perfil | 12.000, cerca de 24 KB |
| Durações por comando | 479 |

`Onda` já usa o formato do RMT, com 15 bits de duração e o nível no bit mais alto. Uma duração maior ocupa várias posições. Os comandos SIRC vão em três quadros.

O cartão é montado para listar ou abrir e desmontado em seguida.

## Emissão

O sinal inteiro é carregado na memória do canal 3 do RMT. O canal usa cinco blocos, os seus e os dos canais de recepção 4 a 7, que não podem ser usados por outro recurso. O loop consulta os bits de conclusão e erro, sem interrupção nem tarefa bloqueada. O canal 3 evita conflito com o LED RGB, que usa o primeiro canal de transmissão.

| Função do serviço | Contrato |
|---|---|
| `iniciar()` | Configura o RMT. Uma falha marca o emissor como indisponível e não impede o boot |
| `emissor()` | Disponibilidade, estado e motivo da falha |
| `transmitir(codigo)` ou `transmitir(onda)` | Ajusta a portadora e inicia o envio. O retorno indica se a emissão começou |
| `atualizar()` | Deve ser chamada no loop. Encerra em erro ou no prazo: 150 ms ou, nos sinais longos, a duração mais 80 ms |
| `cancelar()` | Para o canal se o quadro ainda estiver em envio |

**Enviado** indica que o RMT terminou o quadro. O driver não mede a luz do LED nem recebe resposta do aparelho. Se o canal não puder ser parado, o emissor fica indisponível até reiniciar.

## Tela

Use `linhaLista` no menu e no formulário e `botaoGrade` nos controles. `moverGrade` percorre duas colunas. `botaoGrade` e `moverGrade` aceitam uma última célula larga, hoje sem uso. Ao mover o foco, repinte as duas células afetadas. Ao trocar de protocolo, repinte o protocolo e o endereço, cuja faixa muda.

Os botões sem comando no perfil ficam cinza e não transmitem. Escolher o perfil vale como seleção do aparelho, por isso as grades enviam sem confirmação.

## TV-B-Gone

O catálogo embutido contém 137 entradas para as Américas e 138 para a Europa. O firmware decodifica um sinal por vez e usa o mesmo canal RMT de Controles, com 250 ms entre códigos. Uma frequência zero desativa a portadora para aquele sinal.

Os dados foram adaptados do [TV-B-Gone Kit de Limor Fried e Mitch Altman (Adafruit)](https://github.com/adafruit/TV-B-Gone-kit/blob/4197eeb212aa34b5ad07efb0684102a93195da87/firmware/WORLDcodes.c). A tabela combina regiões e elimina quadros idênticos. Os dados adaptados seguem a licença [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/).
