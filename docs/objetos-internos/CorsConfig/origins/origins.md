# `CorsConfig.origins()`

A lista de origens (domínios) configuradas na última
`cors(app, origins=[...])`. É o que vai no `auth=` da rota: só essas
origens passam na checagem.

```assinatura
cors.origins() -> list
```

`CorsConfig` é o tipo do objeto global `cors` — `type(cors)` responde
exatamente este nome. Na prática quem chama é `cors.origins()`.

---

## Uso

```ps
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)

cors(app, origins=["https://meusite.com"])
post(cors.origins())     # ["https://meusite.com"]

@app.route("/api/dados", methods=cors.options(["GET"]), auth=cors.origins())
funct dados() {
    return jsonify({"msg": "só origem configurada"})
}
```

O detalhe da checagem de origem está em
[`cors.origins()`](../../../jinker/cors/origins/origins.md). O apelido
[`.permiser()`](../permiser/permiser.md) devolve a mesma lista.

---

## Relacionados

- [`cors.origins()`](../../../jinker/cors/origins/origins.md) — a mesma operação na visão do global
- [`.permiser()`](../permiser/permiser.md) — o apelido legado
- [`.local()`](../local/local.md) — o modo estrito, que ignora a lista
