# `Pattern.sub(repl, string, count)`

O `sub` do padrão **compilado** — a mesma operação de
[`regex.sub()`](../../sub/sub.md), com o padrão já preso no objeto: substitui
os casamentos por `repl`.

```assinatura
p.sub(repl: str, string: str, count: int) -> str
```

Os exemplos desta página pressupõem:

```ps contexto
import regex
Object p = regex.compile(r"\d+")
```

---

## Uso

```ps
post(p.sub("#", "a1b22"))          # 'a#b#'
post(p.sub("#", "a1b22", 1))       # 'a#b22' — só o primeiro
```

As regras completas — `\1` no `repl`, `count=0` valendo "todos" — estão em
[`regex.sub()`](../../sub/sub.md).

---

## Relacionados

- [`regex.sub()`](../../sub/sub.md) — versão solta (recebe o padrão)
- [`regex.compile()`](../../compile/compile.md) — cria o `Pattern`
- [`Pattern.split()`](../split/split.md) — corta no casamento, em vez de trocar
