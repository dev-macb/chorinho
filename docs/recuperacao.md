# Cardputer v1.1 — preservação e recuperação

## Capturar a flash atual

Prepare o ambiente e compile uma vez conforme o [guia de desenvolvimento](desenvolvimento.md#instalação-no-windows-x64) para instalar o esptool. Se o Chorinho já estiver gravado, uma nova captura preservará o Chorinho. Mantenha a cópia anterior à primeira gravação.

O backup preserva o conteúdo instalado no momento da leitura, incluindo partições, configurações e possíveis credenciais. Não comprova a origem do firmware. Não inclui microSD nem eFuses. Guarde a pasta em local privado, com uma segunda cópia em armazenamento criptografado. Não publique o manifesto, que contém o MAC.

1. Feche monitores seriais e ferramentas de gravação. Desconecte outros ESP32. Na raiz do Chorinho, execute `.\chorinho.cmd portas` antes de conectar a placa.
2. Siga o [modo de download da M5Stack v1.1](https://docs.m5stack.com/en/core/Cardputer_v1.1). Desconecte o USB, coloque a chave lateral em **OFF**, segure **G0**, conecte um cabo USB-C de dados ao PC e solte G0 quando o aparelho receber energia.
3. Repita a listagem. Confirme a nova porta USB Espressif 303A:1001. Esse identificador é compartilhado entre placas. Verifique fisicamente qual foi conectada. Se a porta não aparecer, confira o cabo e repita a sequência. Não use COM1 ACPI.
4. No PowerShell, informe a porta observada e aguarde as duas leituras completas. A leitura pela ROM pode demorar. Não desconecte o cabo.

```powershell
$porta = Read-Host "Porta USB do Cardputer (COM seguida do numero)"
.\.venv\Scripts\python.exe scripts\backup.py --porta $porta
```

O script usa o esptool 4.5.1 do PlatformIO, sem carregar stub. Configura os parâmetros SPI temporariamente em RAM. Recusa proteção detectada, chip ou capacidade incompatível. Em caso de falha, não force a operação. Um arquivo parcial não serve para restauração.

5. Exija a mensagem de integridade verificada e código de saída zero. Em `%LOCALAPPDATA%\Chorinho\Backups\AAAAMMDD-HHMMSS`, confira `flash.bin` com 8.388.608 bytes e `manifest.json`. O script compara a segunda leitura com a primeira e registra SHA-256. Confira novamente a cópia externa, indicando o diretório que contém os dois arquivos.

```powershell
$pasta = Read-Host "Caminho da pasta do backup"
.\.venv\Scripts\python.exe scripts\backup.py --verificar $pasta
```

6. Desconecte o USB com a chave em OFF. Para iniciar normalmente, ligue novamente sem pressionar G0. Registre a versão exibida, se disponível. A verificação dos arquivos não comprova o funcionamento após uma restauração.

## Recuperação futura, somente após autorização para gravar

**Estado exato da unidade.** Volte ao modo de download, confirme a porta e compare o MAC obtido por `read_mac` com o manifesto. Confira novamente as proteções, a capacidade e a integridade da cópia. Se houver divergência, pare. Para a mesma unidade desprotegida, use o [esptool v4](https://docs.espressif.com/projects/esptool/en/release-v4/esp32s3/esptool/basic-commands.html) com `write_flash` no endereço inicial 0x0 e a imagem integral `flash.bin`, pois a captura começa no byte zero. Isso substitui toda a flash. Não use o binário da aplicação do Chorinho nesse endereço. Não apague antes, não altere eFuses nem force a gravação. Mantenha em modo de download até comparar a flash com a imagem via `verify_flash`. Depois desligue, reinicie sem G0 e teste tela, teclado e configurações.

**Demonstração de fábrica.** Se a cópia estiver indisponível, a [página da M5Stack](https://docs.m5stack.com/en/core/Cardputer_v1.1) oferece o Cardputer v1.1 User Demo Easyloader e o [projeto do fabricante](https://github.com/m5stack/M5Cardputer-UserDemo). A demonstração não recupera preferências pessoais. Após confirmar origem, compatibilidade e autorização, entre em modo de download, selecione a porta no Easyloader, grave a demonstração e reinicie sem G0. Se a ferramenta for bloqueada pelo Windows, não desative as proteções.

O [executável indicado pelo fabricante](https://m5stack.oss-cn-shenzhen.aliyuncs.com/resource/docs/products/core/Cardputer/Cardputer.exe) foi salvo em `%LOCALAPPDATA%\Chorinho\Recovery\Cardputer.exe` sem execução. O Windows informou ausência de assinatura Authenticode. O SHA-256 local abaixo permite detectar mudanças na cópia, sem autenticar o fornecedor.

```text
62C909E5B6AF57FA0B83AD731578D26726F2FD44B641ACD1D7E9621190C42BB3
```

Para testar a rotina sem placa, execute `.\.venv\Scripts\python.exe -m unittest -b scripts.test_backup`. Nenhum teste simulado substitui a captura real.
