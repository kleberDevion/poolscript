# `Pattern.findall(string)`

O `findall` do padrão **compilado** — a mesma operação de
[`regex.findall()`](../../findall/findall.md), com o padrão já preso no
objeto: todos os casamentos, numa lista.

```assinatura
p.findall(string: str) -> list
```

Os exemplos desta página pressupõem:

```ps contexto
import regex
Object p = regex.compile(r"\d+")
```

---

## Uso

```ps
post(p.findall("a1b22c333"))     # ['1', '22', '333']
post(p.findall("sem numero"))    # []
```

O comportamento — grupos mudam o formato da lista, etc. — é o de
[`regex.findall()`](../../findall/findall.md); a única diferença é que o
padrão não vai no argumento.

---

## Relacionados

- [`regex.findall()`](../../findall/findall.md) — versão solta (recebe o padrão)
- [`regex.compile()`](../../compile/compile.md) — cria o `Pattern`
- [`Pattern.search()`](../search/search.md) — só `bool`, sem a lista
