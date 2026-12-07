# `PoolCursor.fetchmany(size)`

Lista com **até** `size` linhas do resultado (dicts). Menos que `size` —
ou até `[]` — quando o resultado está acabando.

```assinatura
cur.fetchmany(size: int) -> list
```

| Parâmetro | Tipo | O que é |
|---|---|---|
| `size` | `int` | quantas linhas no máximo |

`PoolCursor` é o nome, no motor, do cursor que
[`PoolConnection.cursor()`](../PoolConnection/cursor/cursor.md) (ou
[`.execute()`](../PoolConnection/execute/execute.md)) devolve. Os exemplos
desta página pressupõem:

```ps contexto
import sqlite3
PoolConnection conn = sqlite3.connect(":memory:")
PoolCursor cur = conn.cursor()
conn.execute("CREATE TABLE users (id INTEGER PRIMARY KEY, nome TEXT, idade INT)")
conn.execute("INSERT INTO users (nome, idade) VALUES ('Ana', 30), ('Beto', 25), ('Caio', 17)")
```

---

## Uso

```ps
cur.execute("SELECT * FROM users")
bloco = cur.fetchmany(2)
while len(bloco) > 0 {
    post("processando", len(bloco))
    bloco = cur.fetchmany(2)
}
```

É o meio-termo entre [`fetchone()`](../fetchone/fetchone.md) (uma por vez) e
[`fetchall()`](../fetchall/fetchall.md) (tudo de uma vez) — útil em resultado
grande, onde carregar tudo não cabe na memória.

---

## Relacionados

- [`.fetchone()`](../fetchone/fetchone.md) — uma linha só
- [`.fetchall()`](../fetchall/fetchall.md) — todas de uma vez
- [`.execute()`](../execute/execute.md) — roda o SELECT antes
