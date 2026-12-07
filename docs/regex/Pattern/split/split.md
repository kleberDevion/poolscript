# `Pattern.split(string, maxsplit)`

O `split` do padrão **compilado** — a mesma operação de
[`regex.split()`](../../split/split.md), com o padrão já preso no objeto:
corta o texto nos casamentos.

```assinatura
p.split(string: str, maxsplit: int) -> list
```

Os exemplos desta página pressupõem:

```ps contexto
import regex
Object p = regex.compile(r"\d+")
```

---

## Uso

```ps
post(p.split("a1b22c"))            # ['a', 'b', 'c']
post(p.split("a1b22c", 1))         # ['a', 'b22c'] — só o primeiro corte
```

As regras completas — casamento no fio, `maxsplit=0` valendo "sem limite" —
estão em [`regex.split()`](../../split/split.md).

---

## Relacionados

- [`regex.split()`](../../split/split.md) — versão solta (recebe o padrão)
- [`regex.compile()`](../../compile/compile.md) — cria o `Pattern`
- [`Pattern.sub()`](../sub/sub.md) — troca o casamento, em vez de cortar
