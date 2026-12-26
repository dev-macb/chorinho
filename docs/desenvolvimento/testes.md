# Testes e validação

Compilar e passar nos testes não comprova o funcionamento no dispositivo. Uma mudança que toca o hardware precisa das duas etapas.

## Testes automatizados

As suítes em `tests/native/` usam Unity e rodam no computador, no ambiente `native` do PlatformIO. Cobrem o `core`, o formato do perfil e o decodificador de MP3. Não comprovam o funcionamento do hardware.

| Suíte | Cobertura |
|---|---|
| `test_abertura` | Abertura, bloqueio, notificações e cenas |
| `test_ajustes` | Brilho, volume, inatividade, bateria, carga e rádios |
| `test_infravermelho` | Grade, formulário, emissor e quadros NEC |
| `test_navegacao` | Menus, explorador, cartão, áudio, gravador, teclado, diagnóstico, perfil, layout e métricas |
| `test_tempo` | Alarmes, soneca, contagens, Pomodoro e migração dos ajustes |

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

O roteiro completo do MVP. As linhas de Wi-Fi e de aplicativos dependem de funções ainda não implementadas.

| Teste | Resultado esperado |
|---|---|
| Boot sem SD | Menu operante, ausência sinalizada |
| Boot com SD | Montagem e catálogo |
| Navegação | Foco correto, texto legível, retorno |
| Configurações | Valor aplicado e persistido após reinício |
| Arquivos de teste | Criar/navegar/copiar/mover/renomear/excluir |
| SD indisponível/removido | Falha tratada e nova tentativa |
| Wi-Fi próprio | Descobrir, conectar, desconectar e cancelar |
| BLE autorizado | Descobrir, exibir detalhes e cancelar |
| Repouso | Medir a corrente com a tela ligada e apagada sob a mesma carga de trabalho. Confirmar áudio, captura, SD, HID, BLE, IR e alarmes após ciclos de apagar e acordar. |
| Bateria | Comparar a tensão e o percentual no diagnóstico e em Energia. Conferir estabilidade com brilho e áudio em uso. Conectar USB de dados e conferir que o aviso de bateria baixa permanece até o nível de recuperação, mesmo com USB ativo ou indício de carga. |
| IR | Roteiro de infravermelho, abaixo |
| Áudio | Teste curto com volume adequado |
| USB | Serial CDC e teclado físico HID |
| Transferências USB | Copiar nos dois sentidos, ejetar no computador e reabrir o cartão no explorador. Repetir com encerramento por Esc e Enter |
| Interrupções | Conferir a tabela de efeitos do bloqueio, dos avisos e da tela apagada |
| App válido | Copiar novo manifesto ao SD, atualizar, abrir e sair sem recompilar |
| App inválido | Rejeição sem travar |
| Uso repetido | Alternar ferramentas e observar heap mínimo/estabilidade |
| Reiniciar | Menu e configurações recuperados |

### Infravermelho

- [ ] No Cardputer v1.1, abrir as três grades. Conferir foco azul, rótulos legíveis e comandos sem perfil em cinza com motivo. Conferir que Enter sobre um comando sem perfil não inicia transmissão.
- [ ] Em **Enviar código**, alternar entre NEC e NEC estendido, digitar com o teclado físico e conferir que valores inválidos bloqueiam o envio. Conferir Cancelar como seleção inicial e Esc preservando os campos.
- [ ] Confirmar um comando NEC conhecido em aparelho próprio. Observar **Enviando…** e **Enviado**, verificar a reação do aparelho e registrar firmware, modelo, variante NEC, endereço, comando e efeito observado.
- [ ] Repetir o envio com o indicador RGB verde ativo e conferir que o indicador e o IR continuam funcionando.
- [ ] Em bancada, conferir que cancelar interrompe um quadro ainda ativo e que um novo envio funciona em seguida. Com falha de inicialização induzida em bancada, conferir boot normal, indicação de indisponibilidade e envio bloqueado.
- [ ] Com os perfis definidos, conferir no aparelho próprio todos os comandos mapeados, inclusive o ajuste e envio da temperatura do ar-condicionado.

Validação física pendente. O firmware desta etapa aguarda os modelos dos aparelhos para mapear os controles das grades.
