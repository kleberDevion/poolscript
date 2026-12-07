# `PoolConnection.commit()`

Grava as mudanças pendentes (INSERT/UPDATE/DELETE) no banco. Devolve a própria
conexão, pra encadear.

```assinatura
conn.commit() -> PoolConnection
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
conn.execute("INSERT INTO users (nome, idade) VALUES ('Duda', 22)")
conn.commit()        # sem isto o INSERT não persiste
```

SELECT não precisa de `commit` — só escrita. Fora de `using`, o fechamento
sem `commit` descarta o que ficou pendente.

---

## Relacionados

- [`.rollback()`](../rollback/rollback.md) — o oposto: desfaz o pendente
- [`.close()`](../close/close.md) — fecha (sem commit, descarta)
- [`sqlite3.connect()`](../../../sqlite3/connect/connect.md) — quem abre a conexão
