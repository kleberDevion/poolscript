# `RequestProxy.files(field, allowed)`

Todos os arquivos enviados num campo de upload (`multipart/form-data`),
numa `list` de
[`PoolFileUpload`](../../PoolFileUpload/PoolFileUpload.md). Campo sem
arquivo — ou requisição que não é multipart — devolve a lista **vazia**
(`[]`), nunca `Null`.

```assinatura
request.files(field, allowed=Null) -> list
```

`allowed` é uma `list` de extensões permitidas: qualquer arquivo do campo
com extensão fora dela levanta `TypeError` (o upload inteiro é recusado).
Extensão bloqueada por segurança (`.exe`, `.sh`, `.php`, ...) também
levanta. `field` que não é `str` levanta `TypeError`.

Os exemplos desta página pressupõem:

```ps contexto
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)
```

---

## Uso

```ps
@app.route("/galeria", methods=cors.options(["POST"]))
funct galeria() {
    fotos = request.files("fotos", allowed=[".jpg", ".png"])
    salvos = 0
    for each f in fotos {
        f.save("uploads/" + f.name)
        salvos = salvos + 1
    }
    return jsonify({"salvos": salvos})
}
```

O caso de um arquivo só tem atalho em
[`.file()`](../file/file.md). Detalhes em
[`request.files()`](../../../jinker/request/files/files.md).

---

## Relacionados

- [`.file(field, allowed)`](../file/file.md) — o primeiro arquivo do campo
- [`PoolFileUpload`](../../PoolFileUpload/PoolFileUpload.md) — o item da lista
- [`request.files()`](../../../jinker/request/files/files.md) — a mesma operação na visão de uso
