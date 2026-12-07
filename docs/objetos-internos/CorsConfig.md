# `CorsConfig`

> **Objeto interno da linguagem** — você não cria `CorsConfig` na mão:
> é o TIPO de um objeto que a lib `jinker` te entrega pronto.
> Confira com `type(obj)`, que mostra exatamente este nome.

Configuração global de CORS. Instância única por aplicação.

## Métodos e propriedades

| Acesso | O que faz |
|---|---|
| [`.options(subset=Null)`](options/options.md) | cors.options()           → todos os métodos configurados |
| [`.origins()`](origins/origins.md) | cors.origins() → lista de origens configuradas (usado em auth=). |
| [`.permiser()`](permiser/permiser.md) | apelido legado de `.origins()` |
| [`.local()`](local/local.md) | cors.local() → `False` quando foi configurado `cors(app, ..., local=False)` (modo estrito: só a lista de origens vale, nem localhost nem cliente sem `Origin`). |

### `.options(...)`

cors.options()           → todos os métodos configurados
cors.options(["POST"])   → filtra/sobrescreve para a rota

[← índice](objetos-internos.md)
