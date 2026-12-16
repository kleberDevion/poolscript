# `MongoCollection.remove(filtro)`

Remove os documentos que batem com o filtro.

```assinatura
col.remove(filtro: dict) -> Null
```

Os exemplos desta página pressupõem:

```ps contexto
import psodbc
MongoConnection conn = psodbc.connect(driver="mongo", host="localhost", database="loja")
MongoCollection col = conn.collection("produtos")
```

---

## Uso

```ps sem-rodar: precisa do servidor MongoDB
col.remove({"ativo": False})      # remove todos os inativos
col.remove({"nome": "café"})      # remove os cafés
```

> **Cuidado:** `col.remove({})` (filtro vazio) removeria **todos** os
> documentos. Sempre passe um filtro específico, a não ser que seja mesmo essa
> a intenção.

---

## Relacionados

- [`.find()`](../find/find.md) — conferir o que vai ser removido antes
- [`.update()`](../update/update.md) — atualizar em vez de remover
