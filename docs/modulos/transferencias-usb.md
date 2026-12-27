# Transferências USB

[DiscoUsb.cpp](../../src/services/armazenamento/DiscoUsb.cpp) entrega o microSD ao computador como disco de setores de 512 bytes, pela classe MSC. O sistema de arquivos fica sob controle do computador.

## Ciclo da sessão

```mermaid
stateDiagram-v2
    [*] --> Preparando: abrir
    Preparando --> Unidade: cartão aberto
    Preparando --> Falha
    Falha --> Preparando: Enter
    Unidade --> Encerrar: Esc
    Encerrar --> Unidade: Esc
    Encerrar --> [*]: Enter e cartão sincronizado
    Encerrar --> FalhaAoSincronizar: Enter e erro
    Unidade --> Ejetada: computador ejetou
    Ejetada --> [*]
    FalhaAoSincronizar --> [*]
    Falha --> [*]: Esc
```

`Cartao::AcessoUsb` abre o cartão sem montar o FAT, na tarefa `discoUSB`. A abertura é recusada se o volume local estiver em uso. A recíproca também vale. A mídia só é anunciada como presente depois que a abertura termina.

## Leitura e escrita

Os callbacks do USB protegem cada acesso com um mutex e recusam endereços além do fim do cartão. Trechos alinhados vão direto ao cartão. Trechos menores que um setor passam por um setor temporário, com leitura antes da escrita.

## Encerramento

A sessão termina quando o computador ejeta a unidade ou pelo **Esc → Enter** no aparelho. Nos dois casos, o cartão é sincronizado antes de ser liberado. Se a sincronização falhar durante a ejeção, o pedido do computador é recusado e a sessão continua. No encerramento manual, a sessão termina e a tela avisa.

Encerrar no aparelho sem desmontar no computador pode perder dados que ainda estejam no cache do sistema operacional.

## Sincronização de cache

O Arduino-ESP32 2.x rejeita os comandos SCSI de sincronização de cache, `0x35` e `0x91`. A opção `-Wl,--wrap=tud_msc_scsi_cb` permite que o módulo atenda os dois e repasse os demais ao callback original. Revise esse ponto ao atualizar a plataforma.
