# `PoolCursor.close()`

Fecha o cursor. Depois de fechado, usá-lo levanta erro — crie outro pela
[conexão](../PoolConnection/cursor/cursor.md) se precisar de mais comandos.

```assinatura
cur.close() -> Null
```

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
post(cur.fetchall())
cur.close()          # acabou o cursor
```

O cursor **não** fecha a conexão — quem fecha a conexão é
[`.close()`](../PoolConnection/close/close.md) dela.

---

## Relacionados

- [`PoolConnection.close()`](../PoolConnection/close/close.md) — fecha a conexão
- [`PoolConnection`](../../PoolConnection/PoolConnection.md) — a conexão que cria cursores
