# `RequestProxy.text()`

O corpo da requisição como texto, sem parsear — o JSON cru, o HTML, o que
o cliente mandou. Requisição sem corpo devolve `""`.

```assinatura
request.text() -> str
```

**Não tem parâmetro.**

Os exemplos desta página pressupõem:

```ps contexto
from jinker import Jinker, cors, jsonify
Jinker app = Jinker(__name__)
```

---

## Uso

```ps
@app.route("/eco", methods=cors.options(["POST"]))
funct eco() {
    bruto = request.text()           # o corpo como veio
    return jsonify({"recebido": bruto})
}
```

Pra corpo JSON, [`get_json()`](../get_json/get_json.md) devolve o dict já
parseado — `text()` é pra quando o formato não é JSON ou você precisa
conferir o bruto.

---

## Relacionados

- [`.get_json()`](../get_json/get_json.md) / [`.json()`](../json/json.md) — o corpo parseado
- [`request.text()`](../../../jinker/request/text/text.md) — a mesma operação na visão de uso
