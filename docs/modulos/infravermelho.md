# Infravermelho

O módulo transmite códigos NEC e NEC estendido, um quadro por confirmação. A placa não tem receptor.

| Arquivo | Responsabilidade |
|---|---|
| [Infravermelho.h](../../include/core/conectividade/Infravermelho.h) | Formulário, validação hexadecimal, codificador e estado do emissor |
| [Infravermelho.cpp do serviço](../../src/services/conectividade/Infravermelho.cpp) | Configuração do RMT, envio e consulta de conclusão |
| [Infravermelho.cpp da tela](../../src/ui/telas/infravermelho/Infravermelho.cpp) | Grades, formulário e confirmação |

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

## Emissão

O quadro inteiro é carregado na memória do canal 3 do RMT. O loop consulta os bits de conclusão e erro, sem interrupção nem tarefa bloqueada. O canal 3 evita conflito com o LED RGB, que usa o primeiro canal de transmissão.

| Função do serviço | Contrato |
|---|---|
| `iniciar()` | Configura o RMT. Uma falha marca o emissor como indisponível e não impede o boot |
| `emissor()` | Disponibilidade, estado e motivo da falha |
| `transmitir(codigo)` | Inicia um quadro. O retorno indica se a emissão começou |
| `atualizar()` | Deve ser chamada no loop. Encerra em erro ou após 150 ms |
| `cancelar()` | Para o canal se o quadro ainda estiver em envio |

**Enviado** indica que o RMT terminou o quadro. O driver não mede a luz do LED nem recebe resposta do aparelho. Se o canal não puder ser parado, o emissor fica indisponível até reiniciar.

## Tela

Use `linhaLista` no menu e no formulário e `botaoGrade` nos controles. `moverGrade` percorre duas colunas e trata a última célula larga do ar-condicionado. Ao mover o foco, repinte as duas células afetadas. Ao trocar de protocolo, repinte o protocolo e o endereço, cuja faixa muda.

As grades de TV, som e ar-condicionado aguardam perfis de aparelhos. Enquanto não houver comando mapeado, os botões ficam cinza e não transmitem.
