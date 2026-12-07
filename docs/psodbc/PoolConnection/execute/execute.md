# `PoolConnection.execute(sql, params)`

Atalho: roda o SQL num cursor **novo** e devolve o
[`PoolCursor`](../../PoolCursor/PoolCursor.md) — dispensa criar cursor à mão.
Não precisa de `commit` pra SELECT; INSERT/UPDATE/DELETE pedem
[`.commit()`](../commit/commit.md).

```assinatura
conn.execute(sql: str, params: tup) -> PoolCursor
```

| Parâmetro | Tipo | O que é |
|---|---|---|
| `sql` | `str` | o comando SQL, com `?` onde vão os valores |
| `params` | `tup` | tupla com os valores dos `?` — nunca cole texto no SQL (injeção) |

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
cur = conn.execute("SELECT nome, idade FROM users WHERE idade > ?", (18,))
post(cur.fetchall())
conn.commit()
```

DDL (`CREATE`, `DROP`…) devolve `Null` no cursor em vez de linhas — o
detalhe está em
[`PoolCursor.execute()`](../../PoolCursor/execute/execute.md).

---

## Relacionados

- [`.cursor()`](../cursor/cursor.md) — cria o cursor à mão (vários comandos no mesmo)
- [`.commit()`](../commit/commit.md) — grava INSERT/UPDATE/DELETE
- [`PoolCursor`](../../PoolCursor/PoolCursor.md) — o que ele devolve
- [`sqlite3.connect()`](../../../sqlite3/connect/connect.md) — quem abre a conexão
