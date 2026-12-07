# `RequestProxy.get(key)`

Um valor da requisição pelo nome, procurando primeiro na **query string**
e depois no **corpo JSON**. Atalho pra quando você quer só um valor sem
parsear o corpo inteiro.

```assinatura
request.get(key) -> *
```

Na query, chave que vem repetida (`?tag=go&tag=jinga`) devolve a `list`
dos valores; chave única devolve o valor só. No JSON, o valor mantém o
tipo (`int`, `bool`, `list`, ...). Ausente nos dois, `Null`. `key` que
não é `str` levanta `TypeError`.

Os exemplos desta página pressupõem:

```ps contexto
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)
```

---

## Uso

```ps
@app.route("/buscar", methods=cors.options(["GET"]))
funct buscar() {
    termo = request.get("termo")     # da query string
    return jsonify({"buscando": termo})
}

@app.route("/salvar", methods=cors.options(["POST"]))
funct salvar() {
    nome = request.get("nome")       # do corpo JSON
    return jsonify({"salvo": nome})
}
```

A ordem de busca, o caso da chave repetida e o `Null` de ausência estão
em [`request.get()`](../../../jinker/request/get/get.md).

---

## Relacionados

- [`.get_json()`](../get_json/get_json.md) — o corpo inteiro parseado
- [`.text()`](../text/text.md) — o corpo cru
