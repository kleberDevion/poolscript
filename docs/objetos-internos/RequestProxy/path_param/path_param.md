# `RequestProxy.path_param(key)`

O valor de um **parâmetro dinâmico da rota** — a parte do path que virou
variável. Serve pra rotas como `/user/:id`, `/user<id>` e
`/user/<id>`, pegos dentro da funct pelo nome.

```assinatura
request.path_param(key) -> str|Null
```

Ausente (rota sem aquele parâmetro), devolve `Null`. `key` que não é
`str` levanta `TypeError`.

Os exemplos desta página pressupõem:

```ps contexto
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)
```

---

## Uso

```ps
@app.route("/user/<id>", methods=cors.options(["GET"]))
funct perfil() {
    id = request.path_param("id")    # "42" em GET /user/42
    return jsonify({"user_id": id})
}
```

O valor chega como texto e **não tem limite de tamanho** — um JWT de 800
caracteres no path casa inteiro. As sintaxes de rota e o literal depois
do parâmetro estão em
[`request.path_param()`](../../../jinker/request/path_param/path_param.md).

---

## Relacionados

- [`request.path_param()`](../../../jinker/request/path_param/path_param.md) — a mesma operação na visão de uso
- [`Jinker.route()`](../../../jinker/route/route.md) — onde o parâmetro é declarado
- [`.header(key)`](../header/header.md) — o outro acesso pontual da requisição
