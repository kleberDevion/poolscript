# `Response.get(chave)`

Um valor da resposta pelo nome — primeiro nos **cabeçalhos**
(case-insensitive), depois nas **chaves do corpo JSON**. Cabeçalho volta
`str`; chave do JSON mantém o tipo que veio (`int`, `bool`, `list`, ...).

```assinatura
resp.get(chave) -> *
```

Se o mesmo nome existir nos dois, ganha o cabeçalho. Chave ausente devolve
`Null` — cheque com `== Null` se você precisa distinguir "não veio" de
`null` no JSON. Corpo que não é JSON: só cabeçalho acha. `chave` que não
é `str` levanta `TypeError`.

Os exemplos desta página pressupõem:

```ps contexto
import request
Response resp = request.get("https://api.x.com/user/1")
```

---

## Uso

```ps sem-rodar: faz pedido HTTP a um servidor de fora
tipo = resp.get("Content-Type")   # procura primeiro nos headers
nome = resp.get("nome")           # não é header: procura no JSON do corpo
```

Pra vários headers de uma vez, `.headers` é o `dict` inteiro — com as
chaves como vieram do servidor, então `r.headers.get("x-dado")` é `Null`
quando o servidor mandou `X-Dado`; use `.get()` quando a caixa importa.

---

## Relacionados

- [`.get_json()`](../get_json/get_json.md) — só o corpo JSON, sem olhar headers
- [`.json()`](../json/json.md) — o corpo inteiro parseado
- `.headers` — o dict de cabeçalhos, sem procura case-insensitive
