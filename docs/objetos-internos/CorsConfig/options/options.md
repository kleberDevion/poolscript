# `CorsConfig.options(subset)`

Os métodos HTTP que uma rota aceita, a partir da configuração de CORS. Sem
`subset`, devolve a lista configurada na última `cors(app, options=[...])`;
com `subset` (uma `list`), **sobrescreve** pra aquela rota — os métodos
vêm em maiúsculas.

```assinatura
cors.options(subset=Null) -> list
```

`CorsConfig` é o tipo do objeto global `cors` — `type(cors)` responde
exatamente este nome. Na prática quem chama é `cors.options(...)`, dentro
do `methods=` do [`Jinker.route()`](../../../jinker/route/route.md).

---

## Uso

```ps
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)

cors(app, options=["GET", "POST", "DELETE"])
post(cors.options())     # ["GET", "POST", "DELETE"]
```

```ps
@app.route("/api/item", methods=cors.options(["POST"]))   # só POST
funct criar() { ... }
```

Mais de um argumento levanta erro de aridade. O passo a passo do `methods=`
e o porquê do `405` estão em [`cors.options()`](../../../jinker/cors/options/options.md).

---

## Relacionados

- [`cors.options()`](../../../jinker/cors/options/options.md) — a mesma operação na visão do global
- [`.origins()`](../origins/origins.md) — o `auth=` da rota
- [`cors()`](../../../jinker/cors/cors.md) — a configuração global
