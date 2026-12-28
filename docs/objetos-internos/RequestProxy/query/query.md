# `RequestProxy.query(key=Null)`

Devolve a **query string parseada**. Sem argumento, o dict inteiro (todas as
chaves — inclusive as repetidas); com `key`, um valor (ou a lista quando
aquela chave veio repetida). Fora de handler devolve `Null`.

```assinatura
request.query(key=Null) -> dict | str | list | Null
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

## Uso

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

---

## Relacionados

- [`request.query()`](../../../jinker/request/query/query.md) — a mesma operação na visão de uso
- [`.get(key)`](../get/get.md) — query string **ou** corpo JSON
- [`.path_param(key)`](../path_param/path_param.md) — parâmetro de rota
