# `RequestProxy.file(field, allowed)`

O **primeiro arquivo** enviado num campo de upload (`multipart/form-data`),
como um [`PoolFileUpload`](../../PoolFileUpload/PoolFileUpload.md) —
vive em memória, sem arquivo temporário. Campo sem arquivo devolve
`Null`.

```assinatura
request.file(field, allowed=Null) -> PoolFileUpload|Null
```

`allowed` é uma `list` de extensões permitidas (`[".jpg", ".png"]`).
Extensão **bloqueada por segurança** (`.exe`, `.sh`, `.php`, ...) levanta
`TypeError`, e extensão fora de `allowed` também. `field` que não é
`str` levanta `TypeError`.

Os exemplos desta página pressupõem:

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

A lista de extensões bloqueadas, o `allowed` e o caso de vários arquivos
no mesmo campo estão em
[`request.file()`](../../../jinker/request/file/file.md) e
[`.files()`](../files/files.md).

---

## Relacionados

- [`.files(field, allowed)`](../files/files.md) — o mesmo campo com vários arquivos
- [`PoolFileUpload`](../../PoolFileUpload/PoolFileUpload.md) — o que devolve
- [`request.file()`](../../../jinker/request/file/file.md) — a mesma operação na visão de uso
