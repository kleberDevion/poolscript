# `RequestProxy.cookie(nome)`

O valor de um **cookie** que o cliente enviou — parseado do header
`Cookie:`, com a comparação pelo **nome inteiro** (um cookie `sid` não
casa dentro de `notsid`). Ausente, devolve `Null`.

```assinatura
request.cookie(nome) -> str|Null
```

`nome` que não é `str` levanta `TypeError`.

Os exemplos desta página pressupõem:

```ps contexto
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)
```

---

## Uso

```ps
@app.route("/painel", methods=cors.options(["GET"]))
funct painel() {
    sessao = request.cookie("sid")
    if (sessao == Null) {
        return jsonify({"erro": "sem sessão"}), 401
    }
    return jsonify({"pagina": "painel"})
}
```

O parse do header `Cookie:` e o porquê da comparação de nome inteiro
estão em [cookie](../../../jinker/cookie/cookie.md). O
[`Response` do jinker](../../../jinker/JinkerResponse/JinkerResponse.md)
tem o caminho de volta — o `Set-Cookie` que grava o cookie no cliente.

---

## Relacionados

- [cookie](../../../jinker/cookie/cookie.md) — como o cookie viaja e é gravado
- [`.header(key)`](../header/header.md) — o header `Cookie:` cru
