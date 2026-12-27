# Aplicativos externos

O Chorinho executa um app Lua de cada vez pelo menu **Apps → Instalados**. O app é distribuído como uma pasta para copiar ao microSD. O firmware lê o manifesto, valida a versão da API e executa o ponto de entrada quando o usuário escolhe o app.

| Tipo | Entrega | Papel |
|---|---|---|
| Sistema | Flash | Núcleo do firmware |
| Módulo | Firmware e drivers | Expõe uma capacidade do aparelho |
| Ferramenta | Firmware | Usa os serviços nativos |
| App Lua | Cartão microSD | Extensão instalada pelo usuário e executada pela API pública |

A API 1 oferece desenho, teclado, som, tempo e dados salvos. O [Ventura 0.2.0](../../exemplos/apps/ventura/manifesto.json) é o exemplo de integração, junto com o [Olá](../../exemplos/apps/ola/manifesto.json), que demonstra o pacote mínimo. Os testes no computador cobrem o motor e os exemplos. O uso dos apps foi confirmado na placa com o Ventura 0.1.0. A versão 0.2.0 e as medições de memória seguem pendentes.

- [Manual de apps](../manual/apps.md) para instalar, jogar e gerenciar.
- [Guia da API 1](../apps/README.md) para criar e distribuir apps.
- [Módulo Apps](../modulos/apps.md) para a arquitetura e os limites do firmware.
- [Plano do app Chaveiro](app-chaveiro.md) para o medidor de chaves.
- [Plano da plataforma de apps](../../PLANO.md) para etapas, validação e possíveis extensões.
