# `Jinker.route(path, methods=Null, auth=Null, middleware=Null, model=Null)`

Registra uma **rota**: liga um caminho de URL à `funct` declarada logo abaixo
do decorador. Quando alguém acessa esse caminho, o jinker chama a funct e usa
o que ela retorna como resposta.

É o método por trás do `@app.route(...)`: `app` é um `Jinker`, e o decorador
chama este `route` com a próxima `funct`.

```ps
@app.route(path, methods=..., auth=..., middleware=...)
funct nome_da_rota() {
    # request disponível aqui; return vira a resposta
}
```

| Parâmetro | Tipo | Padrão | O que é |
|---|---|---|---|
| `path` | `str` | — | o path da URL (ex: `"/api/hello"`) |
| `methods` | lista | todos do `cors` | métodos HTTP aceitos — use [`cors.options([...])`](../cors/options/options.md) |
| `auth` | lista | origens do `cors` | checagem de origem — use [`cors.origins()`](../cors/origins/origins.md) |
| `middleware` | função | nenhum | roda antes da funct (ver [middleware](../middleware/middleware.md)) |
| `model` | `model` | nenhum | valida o corpo JSON **antes** da funct; torto vira `422` |

Os exemplos desta página pressupõem:

```ps contexto
from jinker import Jinker, cors, jsonify, render
Jinker app = Jinker(__name__)
```

---

## Atalhos por verbo: `get`, `post`, `put`, `patch`, `delete`

Quando a rota responde a **um** método só — que é a maioria — o verbo pode ir
no nome do membro, e aí `methods=` não existe:

```ps
from jinker import Jinker, jsonify, request, cors

app = Jinker(__name__)

model Login() {
    email: str(length=60)
    senha: str
}

@app.post("/login", model=Login, auth=cors.origins())
funct entrar() {
    return jsonify({"ok": True, "email": request.get("email")})
}

@app.get("/perfil")
funct perfil() {
    return jsonify({"quem": "ana"})
}
```

Os cinco recebem os mesmos `auth=`, `middleware=` e `model=` desta página.
Estão explicados em **[post/post.md](../post/post.md)** — inclusive o `405`
abaixo, que é a razão de eles existirem.

## Método errado é `405`, não `404`

Se o **path** está registrado mas o **método** não, a resposta é
`405 Method Not Allowed`, com `Allow:` listando o que a rota (ou as rotas)
daquele path aceita:

```texto
GET /login          (rota declarada só com POST)
→ 405   Allow: POST
  {"error": True, "code": 405, "message": "método inválido: GET /login — a rota aceita POST"}
```

`404` fica reservado pra path que **não existe**. A diferença é o que o front
precisa saber: `405` = "a URL está certa, troque o método"; `404` = "a URL
está errada".

---

## `model=` — o corpo validado antes da funct

A linguagem já tem [`model`](../../linguagem/08-model-e-enum.md) e o `==` que
valida um dict contra ele. Passar o model na rota liga isso na porta de
entrada: o corpo é conferido **antes** de a funct rodar, e corpo torto vira
`422` dizendo qual campo e por quê.

```ps
import jinker
from jinker import request
app = jinker.Jinker(__name__)

model Usuario() {
    nome: str(length=20)
    idade: int
}

@app.route("/user", methods=["POST"], model=Usuario)
funct cria()
{
    # chegou aqui: nome e idade EXISTEM e são do tipo certo.
    # Nenhum `if` de validação neste corpo.
    return {"criado": request.get("nome")}
}
```

O que o cliente recebe:

| corpo enviado | resposta |
|---|---|
| `{"nome": "ana", "idade": 30}` | `200` — a funct rodou |
| `{"nome": "ana"}` | `422` · `campo 'idade': faltando` |
| `{"nome": "ana", "idade": "x"}` | `422` · `campo 'idade': esperava int, veio str` |
| `{"nome": "<21 letras>", "idade": 1}` | `422` · `campo 'nome': no maximo 20 caracteres, veio 21` |
| `{isto nao e json` | `400` · `corpo nao e JSON valido` |

O model valida o **dado**, não só a forma
([08-model-e-enum §8.1.2](../../linguagem/08-model-e-enum.md)): `regex`,
`in`/`not_in`, `min`/`max`, `optional`, outro model como tipo e `list(of=…)`.
Cada um tem a sua frase, e no aninhado ela traz o **caminho** do campo:

```ps
model Endereco() { cep: str(regex="^[0-9]{5}-[0-9]{3}$") }
model Cadastro() {
    nome:     str(regex="^[A-Za-z ]+$")
    idade:    int(min=18, max=120)
    papel:    str(in=["admin", "user"])
    status:   str(not_in=["banido"])
    endereco: Endereco
    tags:     list(of=str, length=3)
}
```

| falha | `422` · `message` |
|---|---|
| regex | `campo 'nome': nao casa com o padrao ^[A-Za-z ]+$` |
| min / max | `campo 'idade': no minimo 18, veio 12` · `campo 'idade': no maximo 120, veio 130` |
| in | `campo 'papel': esperava um de ['admin', 'user'], veio 'x'` |
| not_in | `campo 'status': 'banido' nao e permitido` |
| aninhado | `campo 'endereco.cep': nao casa com o padrao …` · `campo 'endereco': esperava objeto, veio str` |
| `of` | `campo 'tags[1]': esperava str, veio int` |
| `length` em list | `campo 'tags': no maximo 3 itens, veio 4` |

**JSON quebrado é `400`, não `422`**, e a diferença não é decorativa: `422`
significa "entendi o que você mandou e ele não serve", `400` significa "não
consegui nem ler". Quem recebe `422` corrige um campo; quem recebe `400`
corrige o cliente.

A validação é a MESMA do operador `==` — a rota não tem uma segunda noção do
que o model aceita. A única coisa que ela acrescenta é dizer **qual** campo
reprovou, que o `==` não tem como devolver.

Rota sem `model=` não muda em nada.

---

## A funct é capturada automaticamente

Você **não** envolve a funct em chaves extras nem a chama. O `@app.route(...)`
pega a próxima `funct` como o handler da rota:

```ps
@app.route("/", methods=cors.options(["GET"]))
funct inicio() {
    return jsonify({"msg": "olá"})
}
```

A funct **não recebe parâmetros** — `request` já está disponível dentro dela
de graça. E você nunca escreve `inicio()`: o jinker chama quando a URL `/` é
acessada.

---

## Caminho fixo vs. com parâmetro dinâmico

**Fixo** — casa exatamente:

```ps
@app.route("/api/status", methods=cors.options(["GET"]))
funct status() { }
```

**Com parâmetro** — parte do caminho vira variável. Duas sintaxes:

```ps
@app.route("/user:id", methods=cors.options(["GET"]))       # /user/42
funct perfil() { }
@app.route("/user/<id>", methods=cors.options(["GET"]))     # /user/42
funct perfil() { }
```

Pegue o valor dentro da funct com
[`request.path_param("id")`](../request/path_param/path_param.md):

```ps
@app.route("/user/<id>", methods=cors.options(["GET"]))
funct perfil() {
    id = request.path_param("id")
    return jsonify({"user_id": id})
}
```

> As duas formas casam a **mesma** URL: `/user/42`. `:id` marca um
> **segmento** do caminho — `/user:id`, `/user/:id` e `/user/<id>` são
> equivalentes. (Houve uma versão em que `/user:id` só casava a URL colada,
> `/user42`; não faz sentido e não existe mais.)

**Literal depois do parâmetro, no mesmo segmento** — o valor vai até o
literal que o padrão traz logo depois dele (a primeira ocorrência):

```ps
@app.route("/rel/<id>.json")      # /rel/5.json  → id = "5";  /rel/5 → 404
funct rel() { }
@app.route("/faixa/<de>-<ate>")   # /faixa/1-9   → de = "1", ate = "9"
funct faixa() { }
```

O valor de um parâmetro **não tem limite de tamanho** — um JWT de 800
caracteres no path casa e chega inteiro em `request.path_param`. E `%00` no
path (byte nulo codificado) é requisição inválida: `400`, nenhuma rota
responde por ele.
---
## Catch-all: `/<*resto>`
Um parâmetro com `*` depois do `<` captura **o resto do path, inclusive as
barras** — precisa ser o último pedaço do padrão:
```ps
@app.route("/arquivos/<*resto>")
funct arquivo() {
    resto = request.path_param("resto")
    return jsonify({"resto": resto})
}
```
| URL | `resto` |
|---|---|
| `/arquivos` | `""` |
| `/arquivos/` | `""` |
| `/arquivos/a/b/c` | `"a/b/c"` |

É o que permite um router file-system: uma rota só recebe qualquer
profundidade, sem registrar fallback por segmento. `<*resto>` sozinho como
padrão (`@app.route("/<*resto>")`) pega qualquer URL.
---
## Ordem de atendimento
1. **Rota literal** (`/api/status`) — ganha de tudo.
2. **Arquivo estático físico** — `/static/...` e o `static_folder` (só se o
   arquivo existe; ver [static_folder](../static_folder/static_folder.md)).
3. **Rota com parâmetro** (`:id`, `<id>`, `<*resto>`), na ordem de registro.
4. **`index.html` do `static_folder`** (SPA) — URL desconhecida.
5. **404** (ou `405` se o path existe com outro método).

O estático vem antes do parâmetro justamente para um catch-all não engolir os
assets; a rota literal continua vencendo o estático.

---

## Restringindo método e origem

```ps
@app.route(
    "/api/login",
    methods=cors.options(["POST"]),   # só POST
    auth=cors.origins()               # só origens configuradas no cors(app, ...)
)
funct login() {
    return jsonify({"ok": True})
}
```

`methods` e `auth` são **opcionais**. Sem `methods`, vale o conjunto do
`cors(app, ...)` desse servidor. Sem `auth`, não há restrição de origem.

Pra um método só, o atalho diz a mesma coisa sem a lista:
`@app.post("/api/login", auth=cors.origins())` — ver
[post/post.md](../post/post.md).

### `HEAD` vem junto com o `GET`

Uma rota que aceita **GET** responde **HEAD** automaticamente: mesmo status e
mesmos cabeçalhos (`Content-Length` inclusive), **sem o corpo** — é o que a
RFC 9110 manda e serve pra quem só quer checar existência/tamanho:

```ps
@app.route("/relatorio.pdf", methods=cors.options(["GET"]))
funct relatorio() {
    return render("arquivos/relatorio.pdf")
}
```

```bash
curl -I http://localhost:2000/relatorio.pdf
# HTTP/1.1 200 OK
# Content-Length: 184320     ← o tamanho que o GET traria
# (sem corpo)
```

Rota que **não** aceita GET (só POST, por exemplo) devolve `405` no HEAD, igual
ao GET — o path existe, o método não. Do outro lado, pra **fazer** uma
requisição HEAD, use [`request.head()`](../../request/head/head.md).

---

## O que a funct pode retornar

Ver [`JinkerResponse`](../JinkerResponse/JinkerResponse.md) para a tabela
completa. Resumo:

```ps
funct rota() {
    return {"a": 1}                      # dict/lista → JSON 200
    return "texto"                       # string → texto puro 200
    return jsonify({"x": 1}), 201        # JSON com status
    return render("web/index.html")      # arquivo
    return Null                          # 204 sem corpo
}
```

O que não vira resposta é erro do handler e sai como o erro de qualquer
handler, como no Flask: `500` (`{"error": true, "code": 500, "message":
"Erro interno do servidor"}`), e a frase no terminal do servidor, com ou sem
`debug=True`. É o dict ou a lista que não vira JSON (o próprio `app`, por
exemplo, não vira) e a tupla cujo status não segue a regra do
[`.status()`](../JinkerResponse/status/status.md): inteiro de 100 a 999.

```ps
@app.route("/estado")
funct estado() {
    return {"app": app}
}
```

Ao pedir `/estado`, o cliente recebe o `500`, e o terminal mostra:

```texto
[jinker] erro no handler /estado: Object of type Jinker is not JSON serializable
```

O nome vai como texto: `return {"app": app.name}`. A tupla com o status fora
da regra sai igual, com a frase dela:

```texto
[jinker] erro no handler /criar: (corpo, status): codigo HTTP fora da faixa 100..999: 2010
```

---

## Relacionados

- [`request`](../request/request.md) — o que chegou na requisição
- [`JinkerResponse`](../JinkerResponse/JinkerResponse.md) — o que você devolve
- [`middleware`](../middleware/middleware.md) — verificação antes da rota
