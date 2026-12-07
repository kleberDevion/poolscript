# `Response.decode(encoding)`

O corpo da resposta como texto. O `encoding` é **aceito e ignorado**: a
linguagem é UTF-8, e devolver outro encoding seria mudar os bytes — é o
mesmo contrato do `.encode()` de string.

```assinatura
resp.decode(encoding) -> str
```

O corpo é lido tolerante a bytes inválidos. Pra quase tudo, a propriedade
`.text` basta — `decode` existe pra código que passa o encoding por
uniformidade com outras APIs.

Os exemplos desta página pressupõem:

```ps contexto
import request
Response resp = request.get("https://api.x.com/user/1")
```

---

## Uso

```ps sem-rodar: faz pedido HTTP a um servidor de fora
texto = resp.decode("utf-8")
post(texto)
```

Mais de um argumento levanta erro de aridade; falha de transporte da
própria requisição já teria caído antes, no [`request.get()`](../../get/get.md).

---

## Relacionados

- `.text` — o mesmo corpo, sem o parâmetro de encoding
- `.content` — o corpo em bytes crus
- [`.json()`](../json/json.md) — o corpo parseado como JSON
