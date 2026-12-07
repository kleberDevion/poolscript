# `PoolFileUpload.save(destino)`

Grava os bytes do upload em disco, no caminho dado, e devolve o próprio
`PoolFileUpload`. As pastas pai **são criadas** se faltarem.

```assinatura
up.save(destino) -> PoolFileUpload
```

`destino` que não é `str` levanta `TypeError`; falha de gravação levanta o
erro do sistema (`PermissionError`, caminho longo demais, ...). A
gravação é conferida no fechamento — disco cheio não sai com "sucesso" e
arquivo pela metade.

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
    if (up == Null) {
        return jsonify({"erro": "mande o campo 'foto'"}), 400
    }
    up.save("uploads/" + up.name)
    return jsonify({"salvo": up.name, "bytes": up.size})
}
```

Quem quer só os bytes sem gravar, é o [`.bytes()`](../bytes/bytes.md). O
[`.move()`](../move/move.md) é o alias — mesma gravação, com a semântica
de "sair da memória".

---

## Relacionados

- [`.move(destino)`](../move/move.md) — o alias
- [`.bytes()`](../bytes/bytes.md) — os bytes sem gravar
- [`.name`](../../PoolFileUpload.md) / `.ext` / `.size` / `.content_type` — as propriedades
