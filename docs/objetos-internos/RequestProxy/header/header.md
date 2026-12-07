# `RequestProxy.header(key)`

O valor de um **cabeçalho** da requisição, procurado sem diferenciar
maiúscula de minúscula — atalho pra `request.headers` sem precisar do
dict inteiro. Ausente, devolve `Null`.

```assinatura
request.header(key) -> str|Null
```

`key` que não é `str` levanta `TypeError`.

Os exemplos desta página pressupõem:

```ps contexto
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)
```

---

## Uso

```ps
@app.route("/agente", methods=cors.options(["GET"]))
funct agente() {
    ua = request.header("User-Agent")    # acha "user-agent", "USER-AGENT", ...
    if (ua == Null) {
        return jsonify({"erro": "sem User-Agent"}), 400
    }
    return jsonify({"agente": ua})
}
```

Detalhes e casos de borda em
[`request.header()`](../../../jinker/request/header/header.md). Quem
precisa de vários headers de uma vez usa a propriedade `.headers` (o
dict, com as chaves como vieram).

---

## Relacionados

- [`request.header()`](../../../jinker/request/header/header.md) — a mesma operação na visão de uso
- [`.cookie(nome)`](../cookie/cookie.md) — o cookie, que também é header
- `.headers` — o dict de cabeçalhos inteiro
