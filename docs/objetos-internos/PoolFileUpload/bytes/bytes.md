# `PoolFileUpload.bytes()`

Os bytes brutos do upload, como `byte` — pra enviar adiante (resposta,
rede, outro arquivo) sem gravar em disco.

```assinatura
up.bytes() -> byte
```

O conteúdo está em memória; `bytes()` não copia pra nenhum arquivo.

Os exemplos desta página pressupõem uma rota que recebeu upload:

```ps contexto
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)
```

---

## Uso

```ps
@app.route("/replica", methods=cors.options(["POST"]))
funct replica() {
    up = request.file("doc")
    dados = up.bytes()
    return jsonify({"nome": up.name, "recebido": len(dados)})
}
```

Pra gravar, [`.save()`](../save/save.md) (alias `.move`).

---

## Relacionados

- [`.save()`](../save/save.md) / [`.move()`](../move/move.md) — gravar no disco
- [`.size`](../../PoolFileUpload.md) — o tamanho, sem copiar o conteúdo
