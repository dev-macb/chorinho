# Wi-Fi

Caminho: **Módulos → Wi-Fi**.

O Chorinho busca as redes de 2,4 GHz ao abrir a tela. O cachorro gira durante a busca, que leva alguns segundos. A lista mostra até 32 redes, da mais forte para a mais fraca. Pontos de acesso com o mesmo nome e a mesma autenticação aparecem uma vez, com o sinal mais forte. Redes ocultas não aparecem.

Use cima e baixo para percorrer a lista e Enter para ver nome, sinal, canal e autenticação. Os detalhes também informam quando a rede usa uma autenticação que o Chorinho não aceita. **Nova busca** substitui a lista. Esc volta ou cancela a busca em andamento.

Se o Wi-Fi estiver desligado, ele é ligado só durante a busca. A opção salva em **Configurações → Conectividade** não muda. Uma busca já iniciada pode terminar durante o bloqueio, e o resultado fica disponível ao voltar.

## Conectar

Nos detalhes de uma rede, pressione Enter. Redes abertas conectam direto. As demais pedem a senha, de 8 a 63 caracteres:

- a senha aparece oculta, e **Tab** mostra ou oculta;
- Fn com as setas move o cursor;
- a tecla de crase é o Esc do aparelho, por isso uma senha com `` ` `` não pode ser digitada.

O Chorinho aceita redes abertas, WPA2 e WPA3 pessoais. Redes que exigem usuário e senha ou uma página de login não são suportadas. Esc cancela a tentativa, que dura até 20 segundos.

| Mensagem | O que fazer |
|---|---|
| Senha recusada | Digite de novo. Sinal fraco também pode causar essa recusa |
| Rede não encontrada | Aproxime-se do roteador e busque de novo |
| Tempo esgotado | A rede não respondeu. Tente de novo |
| A rede não forneceu IP | Confira o DHCP do roteador |

## Conexão

Com uma rede conectada, **Módulos → Wi-Fi** abre direto nela e mostra nome, endereço IP e sinal. Escolha **Buscar redes** ou **Desconectar**.

Sair da tela, bloquear ou apagar a tela mantém a conexão. Ela termina ao desconectar, ao desligar o Wi-Fi em **Configurações → Conectividade** ou ao reiniciar. Se a rede cair, o Chorinho avisa e não tenta conectar de novo sozinho.

O bloqueio apaga uma senha em digitação.

## Lembrar a rede

Depois de conectar com uma senha digitada, o Chorinho pergunta se deve lembrar a rede. **Cancelar** vem selecionado e não grava nada. Só uma rede é lembrada: aceitar outra substitui a anterior.

Nos detalhes, a rede aparece como **Rede lembrada**, e Enter conecta sem pedir a senha. O Chorinho nunca conecta sozinho. Se a senha for recusada, digite a nova. A anterior só é trocada se você aceitar lembrar de novo.

Para apagar, vá à última linha da lista de redes, **Esquecer rede lembrada**. Ela aparece mesmo que a rede esteja fora de alcance. **Restaurar padrões** também apaga.

> **Atenção:** a senha lembrada fica na memória interna sem cifra. Quem copiar a flash do aparelho consegue lê-la, inclusive em um arquivo de [backup](../desenvolvimento/recuperacao.md). Esquecer remove o registro, mas vestígios podem continuar na flash até o espaço ser reutilizado. Antes de repassar o aparelho, troque a senha da rede.

A rede lembrada não entra no `chorinho.json` nem fica acessível aos apps.
