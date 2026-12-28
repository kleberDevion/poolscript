# `RequestProxy`

> **Objeto interno da linguagem** — você não cria `RequestProxy` na mão:
> é o TIPO de um objeto que a lib `jinker` te entrega pronto.
> Confira com `type(obj)`, que mostra exatamente este nome.

É o que o nome `request` vale **dentro de uma rota**:
`type(request)` ali devolve `RequestProxy`. O motor põe a requisição corrente
no lugar antes de chamar a sua `funct`.

O isolamento entre requisições concorrentes vem do próprio desenho da VM: a
requisição corrente é um campo da VM (`vm->jk_req`), e cada fibra tem o seu
estado — não há tabela por thread nem trava. Uma rota que chama outra rota do
mesmo servidor não embaralha as duas.

## Métodos e propriedades

| Acesso | O que faz |
|---|---|
| [`.file(field, allowed=Null)`](file/file.md) | request.file('campo', allowed=['.jpg', '.png']) → PoolFileUpload |
| [`.files(field, allowed=Null)`](files/files.md) | request.files('campo') → lista de PoolFileUpload |
| [`.get(key)`](get/get.md) |  |
| [`.get_json()`](get_json/get_json.md) |  |
| [`.header(key)`](header/header.md) | request.header('User-Agent') → valor do header (case-insensitive), |
| [`.cookie(nome)`](cookie/cookie.md) | valor do cookie enviado pelo cliente — ver [cookie](../jinker/cookie/cookie.md) |
| `.headers` |  |
| [`.json()`](json/json.md) | Alias de get_json() — o corpo do POST como dict. O JinkerRequest usa |
| `.method` |  |
| `.path` |  |
| [`.path_param(key)`](path_param/path_param.md) | request.path_param('id') → valor do parâmetro dinâmico da rota. |
| [`.query(key=Null)`](query/query.md) | a query string parseada: o dict inteiro, ou um valor com `key` |
| [`.text()`](text/text.md) |  |

### `.header(...)`

request.header('User-Agent') → valor do header (case-insensitive),
ou Null se não existir. Atalho pra request.headers sem precisar do dict
inteiro nem se preocupar com maiúsculas/minúsculas.

### `.json(...)`

Alias de `get_json()` — o corpo do POST como dict. Os dois nomes valem
(`request.json()` e `request.get_json()`).

### `.path_param(...)`

request.path_param('id') → valor do parâmetro dinâmico da rota.
Ex: /sala:id ou /user/<id>

[← índice](objetos-internos.md)
