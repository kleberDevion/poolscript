# `Pattern.match(string)`

O `match` do padrão **compilado** — a mesma operação de
[`regex.match()`](../../match/match.md), com o padrão já preso no objeto: o
texto **inteiro** casa com a expressão?

```assinatura
p.match(string: str) -> bool
```

Os exemplos desta página pressupõem:

```ps contexto
import regex
Object p = regex.compile(r"\d{3}-\d{4}")
```

---

## Uso

```ps
post(p.match("123-4567"))     # True — o texto inteiro casa
post(p.match("123-4567x"))    # False — sobrou "x"
post(p.match("abc"))          # False
```

Pra validar um formato (CPF, e-mail, data), `match` é o certo: garante que
não sobrou nada nas pontas. A diferença entre `match`, `fullmatch` e `search`
está em [match x search](../../match/match.md#match-x-search) da versão
solta — aqui vale a mesma tabela.

---

## Por que compilar

Num laço, o padrão compilado casa sem recompilar a cada volta (as funções do
módulo compilam e jogam fora a cada chamada):

```ps
import regex

Object cep = regex.compile(r"^\d{5}-\d{3}$")
for each c in ["01310-100", "01310100", "abc"] {
    if (cep.match(c)) {
        post(c, "valido")
    }
}
```

---

## Relacionados

- [`regex.match()`](../../match/match.md) — versão solta (recebe o padrão)
- [`regex.compile()`](../../compile/compile.md) — cria o `Pattern`
- [`Pattern.search()`](../search/search.md) — casa em qualquer posição do texto
- [`Pattern.fullmatch()`](../fullmatch/fullmatch.md) — o mesmo `match`, com o nome explícito
