# Perfis de infravermelho

Copie esta pasta para a raiz do cartão SD, como `/infravermelho`. O uso está no [manual](../../docs/manual/infravermelho.md).

Os códigos vêm da [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB), em domínio público (CC0). **Nenhum perfil foi testado em aparelho com o Chorinho.** O mesmo controle costuma servir a vários modelos da marca, mas não a todos.

| Aparelho | Perfis |
|---|---|
| TV | LG, Samsung, Sony |
| Som | JBL Bar 5.1, JBL Cinema SB120 e SB150, LG, Samsung HW-T400, Sony |
| Ar-condicionado | Electrolux ESV09CRO, Hisense DG11J1-99, LG split A e B, Midea portátil MP12, Samsung AR13TYHZCWKN |

- **LG split A e B:** as temperaturas foram calculadas a partir do formato de sinais gravados. Os dois enviam os mesmos dados com aberturas diferentes. Se um não funcionar, tente o outro.
- **Outras marcas:** baixe o arquivo `.ir` do aparelho na Flipper-IRDB e copie para a pasta correspondente.

## Perfis adicionados para Controles

Os seis arquivos abaixo vieram da revisão `677dcea` da Flipper-IRDB, sob [CC0 1.0](https://github.com/Lucaslhm/Flipper-IRDB/blob/677dcea60a8bcfb4071062bbb6bf518768505628/LICENSE). Os testes nativos conferem a leitura e os comandos aceitos pelo firmware.

| Categoria | Perfil | Origem do arquivo |
|---|---|---|
| TV | Hisense 32A4HAU | [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB/blob/677dcea60a8bcfb4071062bbb6bf518768505628/TVs/Hisense/Hisense_32A4HAU.ir) |
| TV | Samsung QN43Q60AAF | [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB/blob/677dcea60a8bcfb4071062bbb6bf518768505628/TVs/Samsung/Samsung_QN43Q60AAF.ir) |
| Som | Bose Solo 5 | [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB/blob/677dcea60a8bcfb4071062bbb6bf518768505628/SoundBars/Bose/Bose_Solo_5.ir) |
| Som | Samsung HW-Q600A | [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB/blob/677dcea60a8bcfb4071062bbb6bf518768505628/SoundBars/Samsung/Samsung_Soundbar_Q600A.ir) |
| Ar-condicionado | Daikin ARC480A41 | [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB/blob/677dcea60a8bcfb4071062bbb6bf518768505628/ACs/Daikin/Daikin_ARC480A41.ir) |
| Ar-condicionado | Midea MAW05R1WBL | [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB/blob/677dcea60a8bcfb4071062bbb6bf518768505628/ACs/Midea/Midea_AC_MAW05R1WBL.ir) |
