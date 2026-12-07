# `PoolConnection.cursor()`

Cria um [`PoolCursor`](../../PoolCursor/PoolCursor.md) novo, pra rodar SQL e
buscar linhas.

```assinatura
conn.cursor() -> PoolCursor
```

`PoolConnection` é o nome, no motor, da conexão que
[`sqlite3.connect()`](../../../sqlite3/connect/connect.md) devolve. Os
exemplos desta página pressupõem:

```ps contexto
import sqlite3
PoolConnection conn = sqlite3.connect(":memory:")
conn.execute("CREATE TABLE users (id INTEGER PRIMARY KEY, nome TEXT, idade INT)")
conn.execute("INSERT INTO users (nome, idade) VALUES ('Ana', 30), ('Beto', 25), ('Caio', 17)")
```

---

## Uso

```ps
PoolCursor cur = conn.cursor()
cur.execute("SELECT * FROM users WHERE idade > ?", (18,))
post(cur.fetchall())
```

Pra um comando só, [`conn.execute()`](../execute/execute.md) é o atalho que
cria o cursor e já devolve ele — criar à mão com `.cursor()` vale quando você
vai rodar vários comandos no mesmo cursor.

---

## Relacionados

- [`.execute()`](../execute/execute.md) — atalho: roda num cursor novo e o devolve
- [`PoolCursor`](../../PoolCursor/PoolCursor.md) — o que ele devolve
- [`sqlite3.connect()`](../../../sqlite3/connect/connect.md) — quem abre a conexão
