# `Pattern.fullmatch(string)`

O mesmo que [`Pattern.match()`](../match/match.md): o texto **inteiro** casa
com a expressão. O nome existe pra quem vem do `re` do Python, onde
`fullmatch` é o casamento total e `match` casa só no começo — na Jinga os dois
são a mesma função.

```assinatura
p.fullmatch(string: str) -> bool
```

Os exemplos desta página pressupõem:

```ps contexto
import regex
Object p = regex.compile(r"\d{3}-\d{4}")
```

---

## Uso

```ps
post(p.fullmatch("123-4567"))     # True
post(p.fullmatch("123-4567x"))    # False
```

Tudo o que [`regex.match()`](../../match/match.md) documenta — validação de
formato, a tabela `match` x `search` — vale aqui igual.

---

## Relacionados

- [`Pattern.match()`](../match/match.md) — a mesma operação, com o nome curto
- [`regex.fullmatch()`](../../fullmatch/fullmatch.md) — versão solta (recebe o padrão)
- [`regex.compile()`](../../compile/compile.md) — cria o `Pattern`
