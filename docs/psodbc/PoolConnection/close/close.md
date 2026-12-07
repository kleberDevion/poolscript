# `PoolConnection.close()`

Fecha a conexão com o banco e libera o arquivo/rede. Depois de fechada, usar
a conexão levanta erro.

```assinatura
conn.close() -> Null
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
conn.commit()        # grava o que estava pendente
conn.close()         # encerra
```

> Se você fez alterações (INSERT/UPDATE/DELETE), chame
> [`.commit()`](../commit/commit.md) **antes** de fechar — senão as mudanças
> não salvas são descartadas.

Dentro de um `using`, o `commit` e o `close` saem sozinhos ao fim do bloco
(ver [visão geral do sqlite3](../../../sqlite3/sqlite3.md#using--commit-e-close-automáticos)).

---

## Relacionados

- [`.commit()`](../commit/commit.md) — salvar antes de fechar
- [`.rollback()`](../rollback/rollback.md) — desfazer em vez de salvar
- [`sqlite3.connect()`](../../../sqlite3/connect/connect.md) — quem abre a conexão
