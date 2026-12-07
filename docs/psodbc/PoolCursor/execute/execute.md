# `PoolCursor.execute(sql, params)`

Roda um SQL. Devolve o **próprio cursor** pra consultas (`SELECT`); pra DDL
(`CREATE`/`DROP`/`ALTER`/`PRAGMA`/`ATTACH`/`DETACH`/`VACUUM`) devolve `Null`.

```assinatura
cur.execute(sql: str, params: tup) -> PoolCursor
```

| Parâmetro | Tipo | O que é |
|---|---|---|
| `sql` | `str` | o comando SQL, com `?` onde vão os valores |
| `params` | `tup` | tupla com os valores dos `?` — nunca cole texto no SQL (injeção) |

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
cur.execute("SELECT * FROM users WHERE idade > ?", (18,))
post(cur.fetchall())
```

**As linhas voltam como `dict`** (nome da coluna → valor), não como tupla:
`linha["nome"]`. `SELECT *` traz todas as colunas nomeadas.

---

## Relacionados

- [`.fetchall()`](../fetchall/fetchall.md) / [`.fetchone()`](../fetchone/fetchone.md) / [`.fetchmany()`](../fetchmany/fetchmany.md) — pegar as linhas
- [`.executemany()`](../executemany/executemany.md) — o mesmo SQL pra vários conjuntos de parâmetros
- [`PoolConnection.execute()`](../PoolConnection/execute/execute.md) — atalho que cria o cursor pra você
