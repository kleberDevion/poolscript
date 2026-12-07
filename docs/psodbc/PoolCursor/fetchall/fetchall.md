# `PoolCursor.fetchall()`

Todas as linhas do resultado, numa **lista de dicts** (`coluna → valor`).

```assinatura
cur.fetchall() -> list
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
cur.execute("SELECT nome, idade FROM users ORDER BY idade")
post(cur.fetchall())
```

Resultado vazio devolve `[]`. Pra ir linha a linha sem carregar tudo, use
[`.fetchone()`](../fetchone/fetchone.md).

---

## Relacionados

- [`.fetchone()`](../fetchone/fetchone.md) — a próxima linha (ou `Null`)
- [`.fetchmany()`](../fetchmany/fetchmany.md) — um bloco de linhas
- [`.execute()`](../execute/execute.md) — roda o SELECT antes
