# `RequestProxy.json()`

O corpo da requisição parseado como JSON — **alias** de
[`.get_json()`](../get_json/get_json.md). Os dois nomes valem igual:
`request.json()` e `request.get_json()` devolvem o mesmo.

```assinatura
request.json() -> *
```

Requisição sem corpo, ou corpo que não é JSON válido, devolve `Null`.
**Não tem parâmetro.**

Os exemplos desta página pressupõem:

```ps contexto
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)
```

---

## Uso

```ps
@app.route("/login", methods=cors.options(["POST"]))
funct login() {
    dados = request.json()            # o dict do corpo
    return jsonify({"ok": True, "email": dados["email"]})
}
```

---

## Relacionados

- [`.get_json()`](../get_json/get_json.md) — o mesmo, com o outro nome
- [`.get(key)`](../get/get.md) — um valor só, query primeiro
- [`request` — o que chegou na requisição](../../../jinker/request/request.md)
