# `PoolFileUpload.move(destino)`

**Alias** de [`.save()`](../save/save.md) — mesma gravação, mesmo
retorno, com a semântica de "mover da memória pro disco". O upload vive em
RAM, sem arquivo temporário; depois do `move`, os bytes estão no
`destino`.

```assinatura
up.move(destino) -> PoolFileUpload
```

Os exemplos desta página pressupõem uma rota que recebeu upload:

```ps contexto
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)
```

---

## Uso

```ps
@app.route("/avatar", methods=cors.options(["POST"]))
funct avatar() {
    up = request.file("foto", allowed=[".jpg", ".png"])
    up.move("uploads/" + up.name)
    return jsonify({"salvo": up.name})
}
```

Código novo pode usar `save` ou `move` — o motor trata os dois igual.

---

## Relacionados

- [`.save(destino)`](../save/save.md) — o mesmo, com o outro nome
- [`.bytes()`](../bytes/bytes.md) — os bytes sem gravar
