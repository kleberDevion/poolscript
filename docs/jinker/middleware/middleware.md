# `Jinker.middleware()`

Registra um **middleware**: a verificação que roda **antes** da funct de uma
rota — tipicamente pra checar autenticação. Se passar, a rota executa; se
barrar, a requisição para no middleware com a resposta que ele devolver.

É o método por trás do `@app.middleware()`: o decorador registra a próxima
`funct` como o middleware da aplicação, e a rota o aplica com
`middleware=app.middleware` (sem parênteses — ver abaixo).

```ps
@app.middleware()
funct nome() {
    # request disponível aqui
    # `pass` libera a rota; `return jsonify(...), 401` barra
}
```

Os exemplos desta página pressupõem:

```ps contexto
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)
```

---

## Declarando

```ps
@app.middleware()
funct verificar() {
    token = request.get("token")
    if (not token) {
        return jsonify({"msg": "sem permissão"}), 401   # BARRA
    }
    pass                                                 # LIBERA
}
```

- **`pass`** — deixa a requisição seguir pra funct da rota.
- **`return jsonify(...), <status>`** — para aqui e devolve isso ao cliente
  (a funct da rota nem roda).

---

## Aplicando numa rota

O middleware **não** roda automaticamente em tudo — você escolhe as rotas
protegidas passando `middleware=app.middleware`:

```ps
# rota livre — sem middleware
@app.route("/api/login", methods=cors.options(["POST"]))
funct login() {
    return jsonify({"ok": True})
}

# rota protegida — o middleware roda primeiro
@app.route("/api/dados", methods=cors.options(["GET"]), middleware=app.middleware)
funct dados() {
    return jsonify({"msg": "área protegida"})
}
```

Acessar `/api/dados` sem token → o middleware responde `401` e `dados()` nunca
roda. Com token válido → o middleware chega no `pass` e `dados()` executa
normalmente.

`middleware=` aceita duas formas, com o mesmo efeito:

| Forma | Quando usar |
|---|---|
| `middleware=app.middleware` | o único middleware da app, o do `@app.middleware()` |
| `middleware=nome_da_funct` | uma funct qualquer, quando você quer mais de um |

Nos dois casos a funct é chamada **sem argumentos** — a requisição vem do
`request`, igual numa rota — e o que ela devolve decide:

| Devolve | Efeito |
|---|---|
| `pass` / nada / `Null` | libera: a rota roda |
| `jsonify(...), <status>` (tupla) | barra: essa é a resposta |
| `JinkerResponse` | barra: essa é a resposta |
| levanta erro | barra: `500`, e o erro vai pro stderr (`[jinker] erro no middleware /rota: ...`) |

`middleware=app.middleware` é **sem parênteses**. Com parênteses,
`app.middleware()` é o registrador do decorador, não o middleware, e a rota é
recusada no registro:

```texto
TypeError: get(middleware=) recebeu o registrador de app.middleware(): escreva middleware=app.middleware, sem parenteses
```

Em rota que é **método de classe**, vale igual — e o path param chega no
método pelo nome (`@app.get("/item/:id")` em `funct item(self, str id)`), mesmo
com um decorador `(*args, **kwargs)` embrulhando o método.

---

## Padrão típico: autenticação por token

```ps
@app.middleware()
funct auth() {
    token = request.get("token")
    if (not token) {
        return jsonify({"erro": "não autorizado"}), 401
    }
    # aqui você validaria o token (jwt.check, consulta no banco, etc.)
    pass
}
```

---

## Relacionados

- [`route`](../route/route.md) — onde `middleware=` é aplicado
- [`request`](../request/request.md) — o middleware inspeciona a requisição
- lib `jwt` — para validar tokens de verdade no middleware
