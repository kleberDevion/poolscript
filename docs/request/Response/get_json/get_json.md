# `Response.get_json(chave)`

O corpo da resposta parseado como JSON. Sem `chave`, devolve o JSON
inteiro (dict, lista, o que for). Com `chave`, devolve só aquele campo —
atalho pra `.json()` seguido de `["chave"]`.

```assinatura
resp.get_json(chave=Null) -> *
```

Corpo que não é JSON válido devolve `Null` (não levanta). Com `chave` e
um JSON que não é dict, também `Null`.

Os exemplos desta página pressupõem:

```ps contexto
import request
Response resp = request.get("https://api.x.com/user/1")
```

---

## Uso

```ps sem-rodar: faz pedido HTTP a um servidor de fora
resp.get_json()          # {"nome": "ana", "idade": 30} — o inteiro
resp.get_json("nome")    # "ana" — só uma chave
```

Pra resposta fora do formato esperado, o `Null` volta e quem segue sem
conferir morre no próximo uso — valide quando o servidor não é seu:

```ps sem-rodar: faz pedido HTTP a um servidor de fora
dados = resp.get_json()
if (dados == Null) {
    post("corpo não é JSON — status", resp.status)
}
```

---

## Relacionados

- [`.json()`](../json/json.md) — o alias sem parâmetro
- [`.get()`](../get/get.md) — headers primeiro, JSON depois
- `.text` — o corpo sem parsear
