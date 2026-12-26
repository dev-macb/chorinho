# Aplicativos

Proposta para o MVP. Nada desta página está implementado.

## Tipos

| Tipo | Entrega | Papel |
|---|---|---|
| Sistema | Flash | Núcleo do firmware |
| Módulo | Firmware/driver | Expõe uma capacidade |
| Ferramenta | Firmware | Utiliza serviços nativos |
| App | Cartão SD | Extensão carregada após instalação manual |

## Implementação mínima

Para comprovar apps adicionáveis sem recompilação, implementar um **runtime declarativo**: o firmware abre uma tela definida por um manifesto JSON. Não interpreta código geral. Isso reduz riscos e esforço do desenvolvedor solo; Lua ou outra linguagem será avaliada posteriormente.

```text
/apps/
└── demo/
    └── manifest.json
```

```json
{
  "id": "demo",
  "name": "Demo",
  "version": "1.0.0",
  "api_version": 1,
  "type": "declarative",
  "permissions": [],
  "screen": {
    "title": "Olá",
    "text": "Aplicativo carregado do cartão SD."
  }
}
```

- ID único, slug simples, nome e valores limitados.
- Rejeitar esquemas/tipos/versões incompatíveis e caminhos com travessia ou absolutos.
- Limites iniciais sugeridos: manifesto até 4 KiB, catálogo de até 32 apps e texto de até 512 caracteres; ajustar após medição.
- Não carregar binários, scripts ou bibliotecas arbitrárias.
- Usar ícone padrão; copiar/excluir app pela estrutura validada de diretório.
- Instalação manual pelo SD, atualização do catálogo pelo firmware.

## Ciclo de vida

```text
Descobrir → Validar → Registrar → Abrir → Eventos
                                   |
                              Encerrar/falhar
                                   |
                          Liberar recursos → Menu
```

Contrato comum com abertura, recebimento de eventos, renderização/atualização e encerramento. Ferramentas nativas podem utilizar o mesmo registro.

## Futuro sistema de apps

API versionada para tela, teclado, armazenamento, rádio, temporizadores e serviços selecionados. Capabilities concedidas explicitamente, acesso limitado a arquivos do app, controle de recursos, tratamento de falhas. Considerar Lua após benchmark; não prometer isolamento forte, pois controles de software não substituem separação robusta entre processos. O runtime declarativo do MVP não autoriza acesso privilegiado.

## Componentes previstos

| Componente | Responsabilidade |
|---|---|
| `AppRegistry` | Descoberta, registro e catálogo de apps e ferramentas |
| `AppRuntime` | Execução declarativa mínima e encerramento |

O manifesto de demonstração ficará em `data/apps/demo/manifest.json` e precisa ser copiado para o cartão. Gravar a flash não transfere arquivos para o SD.
