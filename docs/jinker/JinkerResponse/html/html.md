# `JinkerResponse.html(text, status=Null)`

Define o corpo como **HTML** e o `Content-Type` como
`text/html; charset=utf-8`. Devolve o próprio `JinkerResponse` (encadeável).

```assinatura
html(text: str, status: int = Null) -> JinkerResponse
```

| Parâmetro | Tipo  | Padrão | O que é                                                      |
| --------- | ----- | ------ | ------------------------------------------------------------ |
| `text`    | `str` | —      | conteúdo HTML do corpo                                       |
| `status`  | `int` | `Null` | código HTTP da resposta; `Null` mantém o que já estava (200) |

Os exemplos desta página pressupõem:

```ps contexto
from jinker import Jinker, JinkerResponse
Jinker app = Jinker(__name__)
```

---

## Exemplo

```ps
@app.route("/", methods=["GET"])
funct inicio() {
    return JinkerResponse().html("<h1>Olá</h1>")
}
```

É o atalho de `JinkerResponse().send(corpo, status, "text/html; charset=utf-8")`:
o tipo é declarado pelo chamador, não adivinhado pelo motor.

```ps
JinkerResponse().html("<h1>erro</h1>", 404)
```

## O status segue a regra do [`.status()`](../status/status.md) (100 a 999).

## Relacionados

- [`.send(texto, status, content_type)`](../send/send.md) — texto com tipo escolhido
- [`.json(dados, status)`](../json/json.md) — corpo JSON
