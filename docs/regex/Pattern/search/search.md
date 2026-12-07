# `Pattern.search(string)`

O `search` do padrão **compilado** — a mesma operação de
[`regex.search()`](../../search/search.md), com o padrão já preso no objeto:
casa em **alguma** posição do texto?

```assinatura
p.search(string: str) -> bool
```

Os exemplos desta página pressupõem:

```ps contexto
import regex
Object p = regex.compile(r"\d+")
```

---

## Uso

```ps
post(p.search("abc 42"))      # True — achou "42" no meio
post(p.search("abc"))         # False — número nenhum
```

Pra "começa com", use `^` no padrão (`regex.compile(r"^\d+")`). A tabela
`match` x `search` da [versão solta](../../match/match.md#match-x-search)
vale aqui igual.

---

## Relacionados

- [`regex.search()`](../../search/search.md) — versão solta (recebe o padrão)
- [`regex.compile()`](../../compile/compile.md) — cria o `Pattern`
- [`Pattern.match()`](../match/match.md) — casa o texto inteiro
- [`Pattern.findall()`](../findall/findall.md) — devolve o que achou, não só `bool`
