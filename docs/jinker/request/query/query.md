# `request.query(key=Null)`

Devolve a **query string parseada**. Sem argumento, o dict inteiro (todas as
chaves — inclusive as repetidas); com `key`, um valor (ou a lista quando
aquela chave veio repetida). Antes só existia `.get(chave)` sob demanda: não
havia como listar as chaves. Fora de handler devolve `Null`.

```assinatura
query(key: str = Null) -> dict | str | list | Null
```

| Parâmetro | Tipo  | Padrão | O que é                                       |
| --------- | ----- | ------ | --------------------------------------------- |
| `key`     | `str` | `Null` | chave a pegar; `Null` devolve a query inteira |

Os exemplos desta página pressupõem:

```ps contexto
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)
```

---

## Exemplos

`/buscar?termo=jinga&pagina=2`:

```ps
@app.route("/buscar", methods=cors.options(["GET"]))
funct buscar() {
    q = request.query()            # {"termo": "jinga", "pagina": "2"}
    termo = request.query("termo") # "jinga"
    return jsonify({"q": q, "termo": termo})
}
```

Chave repetida (`/tags?tag=go&tag=jinga`):

```ps
@app.route("/tags", methods=cors.options(["GET"]))
funct tags() {
    tag = request.query("tag")     # ["go", "jinga"]
    return jsonify({"tag": tag})
}
```

`key` ausente → `Null` (como `.get`). Valores são **strings**, do jeito que
vieram na URL.
No Flast o `Ctx["query"]` passou a ser `request.query()`, então um handler vê a
query inteira sem precisar enumerar chaves.

---

## Relacionados

- [`.get(chave)`](../get/get.md) — query string **ou** corpo JSON
- [`.path_param(chave)`](../path_param/path_param.md) — parâmetro de rota
