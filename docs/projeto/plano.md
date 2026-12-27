# Plano de execução

Uma etapa só é marcada depois da validação na placa. O andamento do código está nos [requisitos](requisitos.md).

## Etapa 0 — Ambiente

- [x] Configurar o perfil do Cardputer v1.1 e os testes nativos.
- [x] Validar a cópia integral da flash antes de gravar o diagnóstico.
- [x] Adotar o nome Chorinho e manter o código próprio em português.
- [x] Confirmar na placa a orientação horizontal de 240 × 135 px.
- [ ] Validar na placa as teclas de direção, confirmação e retorno.

## Etapa 1 — Fundação (P0)

- [ ] Entry point com boot padrão e inicialização segura dos serviços.
- [ ] Drivers oficiais, logger, input, configurações.
- [ ] Validar componentes visuais, menu horizontal e navegação na placa.
- [ ] SD, gerenciador de arquivos e visualizador de texto limitado.
- [ ] Diagnóstico, ajustes e recuperação.
- [ ] Build e testes locais.

## Etapa 2 — Módulos e ferramentas (P1)

- [ ] Wi-Fi e BLE com estados, listas limitadas e cancelamento.
- [ ] IR de aparelho próprio, USB serial, terminal, áudio e energia.
- [ ] Diagnóstico de capacidades reais da expansão.
- [ ] Compartilhar serviços entre telas e revisar tratamento de falhas.
- [ ] Build, testes e relatório de uso de memória.

## Etapa 3 — Apps (P2)

- [x] Registro de aplicativos e contrato de ciclo de vida.
- [x] Descoberta, validação e catálogo de manifestos.
- [x] Execução Lua e exemplos Olá e Ventura para o microSD.
- [x] Atualização de catálogo, remoção protegida e retorno seguro.
- [x] Testes nativos de apps e [guia da API 1](../apps/README.md).
- [ ] Validação física do [roteiro de apps](../desenvolvimento/testes.md#apps-lua).

## Etapa 4 — Entrega

- [x] Workflow de compilação, testes, verificação de camadas e publicação do binário.
- [ ] Registrar caminhos de binários, versões e configurações.
- [ ] Documentar build, gravação, recuperação, exemplo de app e roadmap.
- [ ] Testar hardware somente com revisão, porta e autorização de gravação confirmadas.
- [ ] Registrar requisitos atendidos, limitações e testes que dependem do dispositivo.

## Testes automatizados previstos

Alvo do MVP. O terminal ainda não tem código nem testes.

- Navegação e seleção, retorno no limite da pilha.
- Defaults, validação de preferências, valores inválidos.
- Manifestos válidos, malformados, duplicados, grandes e incompatíveis.
- Caminhos inválidos, proteção contra travessia de diretórios, colisão de nomes.
- Estados de módulos, cancelamento/timeout com adaptadores de teste quando viável.
- Terminal: comandos conhecidos, inválidos e entradas grandes.

Testes nativos não comprovam comunicação física.

## Antes de gravar a placa

1. Confirmar revisão física, porta e autorização expressa para substituir o firmware existente.
2. Fazer backup da flash atual com esptool compatível, se permitido pelo dispositivo. Conferir tamanho/checksum e preservar privadamente: pode conter dados sensíveis.
3. Registrar procedimento de recuperação do fabricante e firmware de restauração.
4. Gravar somente o build correspondente à revisão e configuração validada.
5. Não apagar toda a flash desnecessariamente nem alterar eFuses, secure boot ou flash encryption.
6. Em caso de falha, seguir modo de gravação/recuperação documentado para a revisão.

Sem autorização ou dispositivo disponível, limitar ao build/testes locais e fornecer instruções ao usuário.

## Definição de pronto

- [ ] Compila para perfil de placa confirmado e passa nos testes disponíveis.
- [ ] Cinco categorias do menu exibidas e navegáveis.
- [ ] Boot independente de SD e rádio.
- [ ] Recursos acessados por contratos compartilhados.
- [ ] RF01–RF25 atendidos ou bloqueios específicos claramente registrados (não marcar incompletos como prontos).
- [ ] Um app Lua é instalado e executado na placa a partir do microSD, sem recompilar o firmware.
- [ ] Operações tratam erros, limites e cancelamento; ações destrutivas confirmadas.
- [ ] Metas de desempenho e memória medidas quando possível; desvios informados.
- [ ] Binários, documentação, limitações e checklist de hardware disponíveis.

**Compilado não significa testado no dispositivo.** Declarar o MVP validado fisicamente somente após executar o checklist real. Se a sessão não permitir concluir algum item, registrar exatamente o que falta em vez de ampliar ou reduzir silenciosamente o escopo.

## Backlog pós-MVP

- Runtime interpretado (avaliar Lua ou alternativa leve).
- API de permissões e atualização assistida de pacotes de apps.
- Wi-Fi AP, outros serviços GATT, comunicação de dados e periféricos próprios.
- Editor de texto.
- A expansão no Cardputer ADV fica para o longo prazo, incluindo a validação de GPIO, PWM, I2C, SPI e UART.
- Integrar extensões M5 de RFID, NFC, GPS e LoRa nos módulos correspondentes. A entrada **Módulos externos** de **Infravermelho** segue esse padrão para um futuro receptor IR.
- Sub-GHz mediante hardware adequado.
- Temas, OTA, suporte a outras placas e distribuição de apps.
- Otimizações de energia, RAM e flash orientadas por medições.

## Referências

- [Cardputer original](https://docs.m5stack.com/en/core/Cardputer)
- [Cardputer v1.1](https://docs.m5stack.com/en/core/Cardputer_v1.1)
- [Cardputer-Adv](https://docs.m5stack.com/en/core/Cardputer-Adv)
- [Biblioteca M5Cardputer](https://github.com/m5stack/M5Cardputer)
- [M5Unified](https://github.com/m5stack/M5Unified)
- [M5GFX](https://github.com/m5stack/M5GFX)
- [ESP32-S3 / ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/)
- [Esptool](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/)

Verificar a documentação vigente e licenças das dependências antes de implementar.

## Instrução para o Codex

> Utilize as páginas de `docs/projeto` como especificação do MVP. Inspecione primeiro o repositório e confirme a revisão física. Implemente P0 → P1 → P2, mantendo o projeto compilável e evitando abstrações desnecessárias. Execute testes após mudanças relevantes. Não adicione funcionalidades do backlog ao MVP, não invente capacidades do hardware e não grave o dispositivo sem autorização. Em caso de bloqueio, avance nas partes independentes e sinalize o que precisa ser confirmado. No final, apresente código criado, requisitos atendidos, resultado de build/testes, caminhos dos binários, limitações e próximos passos para validação física.
