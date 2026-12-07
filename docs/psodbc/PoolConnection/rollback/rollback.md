# `PoolConnection.rollback()`

Desfaz as mudanças pendentes — tudo desde o último `commit` some. Devolve a
própria conexão, pra encadear.

```assinatura
conn.rollback() -> PoolConnection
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
conn.execute("DELETE FROM users")
conn.rollback()      # o DELETE é desfeito — a tabela volta inteira
```

---

## Relacionados

- [`.commit()`](../commit/commit.md) — gravar o pendente, em vez de desfazer
- [`.close()`](../close/close.md) — fecha (sem commit, descarta)
- [`sqlite3.connect()`](../../../sqlite3/connect/connect.md) — quem abre a conexão
