# `PoolCursor.executemany(sql, params)`

Roda o **mesmo** SQL uma vez pra cada item da sequência — o jeito de fazer
vários INSERT de uma vez.

```assinatura
cur.executemany(sql: str, params: list) -> PoolCursor
```

| Parâmetro | Tipo | O que é |
|---|---|---|
| `sql` | `str` | o comando SQL, com `?` onde vão os valores |
| `params` | `list` | lista de tuplas, uma por execução |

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
cur.executemany("INSERT INTO users (nome, idade) VALUES (?, ?)",
                [("Duda", 22), ("Eli", 41)])
conn.commit()
```

---

## Relacionados

- [`.execute()`](../execute/execute.md) — um comando só
- [`.commit()`](../PoolConnection/commit/commit.md) — grava os INSERT
- [`PoolConnection`](../../PoolConnection/PoolConnection.md) — a conexão que criou o cursor
