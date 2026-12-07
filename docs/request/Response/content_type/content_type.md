# `Response.content_type(esperado)`

Valida o `Content-Type` da resposta **antes** de você processar o corpo.
Bateu, devolve o próprio `Response` — dá pra encadear no `save` numa linha
só. Não bateu, levanta `TypeError` e a execução cai no `try/catch`.

```assinatura
resp.content_type(esperado) -> Response
```

A comparação é só a parte antes do `;` (o `charset` fica de fora), em
minúsculas e sem espaços das pontas: esperar `"application/pdf"` casa com
`"Application/PDF; charset=binary"`.

Os exemplos desta página pressupõem:

```ps contexto
import request
str url = "https://exemplo.com/relatorio.pdf"
```

---

## Uso

```ps sem-rodar: faz pedido HTTP a um servidor de fora
try {
    arq = request.get(url).content_type("application/pdf").save("doc.pdf")
    post("salvo:", arq.name)
}
catch (TypeError e) {
    post("não é PDF:", e)
}
```

`esperado` que não é `str` levanta `TypeError`. A mensagem do erro diz o
que veio e o que se esperava — `"Content-Type inesperado — esperado
'application/pdf', veio 'text/html'"`.

---

## Relacionados

- [`.save()`](../save/save.md) — o encadeamento típico: validar e gravar
- [`.get()`](../get/get.md) — lê um header só (inclusive `Content-Type`) sem validar
- [`Response`](../Response.md) — as outras propriedades da resposta
