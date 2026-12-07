# `RequestProxy.get_json()`

O corpo da requisição parseado como JSON — o dict/lista que o cliente
mandou no POST. Requisição sem corpo, ou corpo que não é JSON válido,
devolve `Null` (não levanta).

```assinatura
request.get_json() -> *
```

`RequestProxy` é o tipo do `request` **dentro de uma rota**: é o nome que
o motor põe no lugar antes de chamar a sua `funct`, e `type(request)`
responde exatamente este nome. Fora de rota não há requisição corrente.

**Não tem parâmetro.** Chamar `get_json("chave")` levanta erro de aridade —
o atalho de chave é o [`.get()`](../get/get.md).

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
    dados = request.get_json()        # o dict do corpo
    if (dados == Null) {
        return jsonify({"erro": "corpo não é JSON"}), 400
    }
    return jsonify({"ok": True, "email": dados["email"]})
}
```

O passo a passo e os casos de borda estão em
[`request.get_json()`](../../../jinker/request/get_json/get_json.md). O
[`.json()`](../json/json.md) é o alias: os dois nomes valem igual.

---

## Relacionados

- [`.json()`](../json/json.md) — o alias
- [`.get(key)`](../get/get.md) — query primeiro, JSON depois
- [`.text()`](../text/text.md) — o corpo sem parsear
