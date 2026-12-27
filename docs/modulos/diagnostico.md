# Diagnóstico

[Diagnostico.h](../../include/core/sistema/Diagnostico.h) controla os seis testes, e o [serviço](../../src/services/sistema/Diagnostico.cpp) lê os discos e emite o som. Os testes não alteram preferências nem gravam no cartão.

| Teste | Funcionamento |
|---|---|
| Teclado | Representa as 56 teclas em um mapa de 64 bits, uma por posição da matriz de 14 × 4. Ignora o Enter que abriu o teste e reserva Esc para sair |
| Tela | Percorre sete padrões de cor |
| Áudio | Tom de 880 Hz por 180 ms no canal 1, com volume reduzido. O volume do canal é restaurado depois |
| Bateria | Exibe a medição do módulo de energia |
| Rádios | Consulta o estado sem alterá-lo |
| Memória e SD | Consulta o SPIFFS, monta o cartão, lê a raiz e desmonta, na tarefa `diagSD` |

A saída do painel fica bloqueada enquanto a consulta dos discos estiver em andamento, porque ela usa o mesmo volume do explorador.

**Configurações → Sobre** mostra versão, CPU, heap e flash, lidos ao abrir a tela.

## Registros na serial

A 115200 baud, o firmware informa:

- no boot, a versão, a placa e o tamanho da tela;
- falhas de NVS, rádio e IR;
- mudanças de carga, com o prefixo `Energia:`;
- etapas do Bluetooth, com o prefixo `BLE:`.

A serial não aceita comandos. A variante de medição acrescenta as linhas descritas em [desempenho](../interface/desempenho.md#transporte).
