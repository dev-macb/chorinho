# Requisitos

## Requisitos funcionais

**P0:** fundação. **P1:** recursos nativos. **P2:** extensibilidade mínima. As três etapas integram o MVP e devem ser implementadas nessa ordem. A coluna de situação trata apenas do código e não substitui a [validação na placa](../desenvolvimento/testes.md#validação-na-placa).

| ID | Prioridade | Requisito / aceite | Situação no código |
|---|---|---|---|
| RF01 | P0 | Boot com bootloader padrão; inicializar display, teclado e serviços necessários; chegar ao menu mesmo sem SD ou conectividade. | Implementado |
| RF02 | P0 | Apresentar exatamente as cinco categorias; seleção clara e navegação pelo teclado. | Implementado |
| RF03 | P0 | Abrir telas, voltar, manter foco coerente e cancelar atividades. | Implementado |
| RF04 | P0 | Listas, detalhes, diálogo, entrada de texto, progresso e feedback de erros; sem cortes. | Implementado |
| RF05 | P0 | Ler teclas, modificadores e repetição sem disparos acidentais. | Parcial. Sem repetição automática ao manter a tecla |
| RF06 | P0 | Validar e persistir brilho/volume suportados; aplicar e restaurar defaults com confirmação. | Implementado |
| RF07 | P0 | Montar SD, mostrar estado/espaço quando suportado, tratar ausência e oferecer nova tentativa. | Implementado |
| RF08 | P0 | Navegar em diretórios, criar pasta, renomear, copiar/mover e excluir arquivos com confirmação; tratar colisão, nome inválido, espaço insuficiente e mídia removida. | Implementado. Copiar e mover valem só para arquivos |
| RF09 | P0 | Visualizar texto com leitura limitada; não carregar arquivos grandes integralmente. Memória interna mostra informações, não expõe NVS ou memória bruta. | Implementado |
| RF10 | P0 | Mostrar versão, revisão configurada, heap livre/mínimo, flash e estado dos periféricos; bateria apenas quando leitura confiável. | Parcial. A revisão da placa aparece só na serial |
| RF11 | P0 | Logs seriais de boot, erros e operações relevantes, sem segredos. | Parcial. Sem níveis nem registro das operações no SD |
| RF12 | P0 | Retorno ao menu após falha recuperável; reinício controlado e procedimento documentado de recuperação. | Implementado |
| RF13 | P1 | Ativar/desativar Wi-Fi; buscar redes e mostrar SSID, RSSI, canal e autenticação quando informados pelo SDK. | Parcial. Liga e desliga, sem busca |
| RF14 | P1 | Conectar a rede própria/autorizada, mostrar estado e IP, desconectar. Não registrar senha ou persistir credencial por padrão; verificar comportamento do SDK. | Não iniciado |
| RF15 | P1 | Ativar/desativar BLE; descobrir anunciantes, listar nome/endereço quando disponíveis e RSSI; limitar resultados, duração e permitir cancelar. | Implementado |
| RF16 | P1 | Transmitir um código IR conhecido, selecionado e confirmado para aparelho próprio; não depender de receptor inexistente. | Implementado, com perfis no SD. Os perfis enviam sem confirmação |
| RF17 | P1 | Exibir capacidades GPIO/expansão validadas da revisão; não ativar pinos desconhecidos; preparar integração externa. | Não iniciado |
| RF18 | P1 | Comunicação USB serial para logs/comandos; conectar/desconectar sem bloquear o sistema. | Parcial. Registros sem comandos |
| RF19 | P1 | Ajustar volume, reproduzir teste curto em volume seguro e exibir disponibilidade do microfone; sem gravação automática. | Implementado |
| RF20 | P1 | Terminal restrito a comandos internos: help, version, status, storage, clear e exit; sem shell arbitrário. | Não iniciado |
| RF21 | P1 | Ajustar brilho/timeout e realizar suspensão simples da tela quando suportada; restaurar por entrada. | Implementado |
| RF22 | P2 | Descobrir e validar manifestos Lua em `/apps`; classificar apps válidos e apresentar o motivo das recusas. | Implementado |
| RF23 | P2 | Executar `principal.lua` com a API 1; permitir sair e liberar recursos; incluir pacotes de exemplo instaláveis pelo microSD. | Implementado |
| RF24 | P2 | Atualizar catálogo, ocultar ou mostrar apps e remover uma pasta de app validada com confirmação. | Implementado |
| RF25 | P2 | Documentar e versionar o contrato público do pacote, da API e do ciclo de vida; recusar versões incompatíveis. | Implementado |

### Limites funcionais

Ponto de acesso Wi-Fi, GATT BLE além do teclado HID, comunicação UDP/TCP/HTTP, PWM, I2C/SPI/UART completos e editor de texto são evoluções posteriores. GPIO/expansão é diagnóstico e integração preparada no MVP; leitura/escrita efetiva requer pinagem e dispositivo confirmados. Não criar comandos que retornem sucesso fictício.

## Requisitos não funcionais

Metas quantitativas são propostas e precisam ser medidas no dispositivo.

| ID | Categoria | Requisito e critério |
|---|---|---|
| RNF01 | Desempenho | Meta de boot ≤ 3 s até menu em condições usuais; SD lento/radio não deve bloquear indefinidamente. |
| RNF02 | Latência | Meta de resposta local ≤ 100 ms. Operações demoradas com progresso, timeout e cancelamento quando possível. |
| RNF03 | Memória | Medir heap livre e mínimo, evitar buffers grandes e alocação baseada em entrada não validada. |
| RNF04 | Flash | Meta de ocupação ≤ 80% da partição de app, não da flash bruta. |
| RNF05 | Energia | Desativar rádio/periféricos desnecessários; ajustar brilho e inatividade. |
| RNF06 | Usabilidade | Layout 240 × 135 legível, português com acentos, foco visível e retorno consistente. |
| RNF07 | Manutenibilidade | Código coeso, módulos independentes, configuração de placa centralizada. |
| RNF08 | Extensibilidade | Instalar e atualizar apps Lua pelo microSD sem recompilar o firmware; API pública versionada. |
| RNF09 | Confiabilidade | Tratar ausência de SD, falha de periféricos, manifestos e conexão sem congelar navegação. |
| RNF10 | Recuperação | Reinício controlado e procedimento de reinstalação; não desabilitar watchdog para mascarar falhas. |
| RNF11 | Segurança | Validar entradas, tamanhos e caminhos; confirmar ações destrutivas; restringir os apps à fonte Lua e à API exposta, com limites de memória e tempo. |
| RNF12 | Privacidade | Sem telemetria; não registrar credenciais ou informações sensíveis. |
| RNF13 | Compatibilidade | Revisão física documentada e dependências fixadas após validação. |
| RNF14 | Testabilidade | Testes unitários independentes de hardware e roteiro de integração manual. |
| RNF15 | Reprodutibilidade | Build local/CI coerente e artefato identificado por versão. |
| RNF16 | Documentação | README, instruções de instalação/recuperação, API e limitações atualizados. |
| RNF17 | Sustentabilidade | Evitar complexidade e dependências desnecessárias em projeto individual. |
