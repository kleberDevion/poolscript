# `Response.json()`

O corpo da resposta parseado como JSON — dict, lista, o que o servidor
mandou. Corpo que não é JSON válido devolve `Null` (não levanta).

```assinatura
resp.json() -> *
```

É o [`.get_json()`](../get_json/get_json.md) sem parâmetro: os dois nomes
valem igual.

Os exemplos desta página pressupõem:

```ps contexto
import request
Response resp = request.get("https://api.x.com/user/1")
```

---

## Uso

```ps sem-rodar: faz pedido HTTP a um servidor de fora
if (resp.ok) {                        # status 2xx?
    dados = resp.json()               # dict
    post(dados["nome"])
} else {
    post("erro", resp.status)
}
```

`json()` **não** confere o `Content-Type` — só tenta parsear. Servidor que
errou o tipo mas mandou JSON parseia do mesmo jeito; e resposta de erro
HTML (a página 500 do proxy, por exemplo) volta `Null`, não dict.

---

## Relacionados

- [`.get_json(chave)`](../get_json/get_json.md) — o mesmo parse, com atalho de chave
- [`.get(chave)`](../get/get.md) — headers primeiro, JSON depois
- [`.content_type()`](../content_type/content_type.md) — validar o tipo antes de confiar no corpo
