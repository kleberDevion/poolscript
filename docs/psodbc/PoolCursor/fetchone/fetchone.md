# `PoolCursor.fetchone()`

A próxima linha do resultado — um `dict` (`coluna → valor`) — ou `Null` quando
as linhas acabaram.

```assinatura
cur.fetchone() -> dict|Null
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
cur.execute("SELECT * FROM users ORDER BY idade")
linha = cur.fetchone()
while linha != Null {
    post(linha["nome"])
    linha = cur.fetchone()
}
```

Cada chamada consome uma linha: a segunda `fetchone()` devolve a linha
seguinte, e assim por diante, até o `Null` do fim.

---

## Relacionados

- [`.fetchall()`](../fetchall/fetchall.md) — todas de uma vez
- [`.fetchmany()`](../fetchmany/fetchmany.md) — um bloco de linhas
- [`.execute()`](../execute/execute.md) — roda o SELECT antes
