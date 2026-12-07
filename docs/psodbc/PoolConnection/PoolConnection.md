# `PoolConnection` — conexão com banco SQLite

> **Objeto interno da linguagem** — você não cria `PoolConnection` na mão:
> é o que [`sqlite3.connect()`](../../sqlite3/connect/connect.md) devolve.
> Confira com `type(conn)`, que mostra exatamente este nome.

O caminho é `connect` → `cursor` → `execute` → `fetch`. A visão geral, com
exemplo completo que roda inteiro, está em
[sqlite3](../../sqlite3/sqlite3.md).

| Método | Devolve | O que faz |
|---|---|---|
| [`.cursor()`](cursor/cursor.md) | `PoolCursor` | cria um cursor novo |
| [`.execute(sql, params)`](execute/execute.md) | `PoolCursor` | atalho: roda o SQL num cursor novo e o devolve |
| [`.commit()`](commit/commit.md) | `PoolConnection` | grava as mudanças pendentes (encadeável) |
| [`.rollback()`](rollback/rollback.md) | `PoolConnection` | desfaz as mudanças desde o último commit (encadeável) |
| [`.close()`](close/close.md) | `Null` | fecha a conexão |

> **Precisa de `commit()`** depois de INSERT/UPDATE/DELETE, senão a mudança não
> persiste. SELECT não precisa. Dentro de `using`, commit e close saem
> sozinhos no fim do bloco.

[← índice](../psodbc.md)
