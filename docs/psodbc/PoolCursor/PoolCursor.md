# `PoolCursor` — cursor de consulta

> **Objeto interno da linguagem** — você não cria `PoolCursor` na mão:
> é o que [`PoolConnection.cursor()`](../PoolConnection/cursor/cursor.md)
> (ou [`.execute()`](../PoolConnection/execute/execute.md)) devolve.
> Confira com `type(cur)`, que mostra exatamente este nome.

Roda SQL e busca as linhas. **As linhas voltam como `dict`** (nome da
coluna → valor), não como tupla.

| Método | Devolve | O que faz |
|---|---|---|
| [`.execute(sql, params)`](execute/execute.md) | `PoolCursor` | roda um SQL; `Null` pra DDL |
| [`.executemany(sql, params)`](executemany/executemany.md) | `PoolCursor` | o mesmo SQL pra cada item da lista |
| [`.fetchall()`](fetchall/fetchall.md) | `list` | todas as linhas |
| [`.fetchone()`](fetchone/fetchone.md) | `dict`\|`Null` | a próxima linha, ou `Null` no fim |
| [`.fetchmany(size)`](fetchmany/fetchmany.md) | `list` | até `size` linhas |
| [`.close()`](close/close.md) | `Null` | fecha o cursor |

[← índice](../psodbc.md)
