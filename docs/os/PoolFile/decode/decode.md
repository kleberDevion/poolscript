# `PoolFile.decode(encoding="utf-8", errors="strict")`

Interpreta os bytes do `PoolFile` como texto e devolve a **`str`**. É o mesmo
`decode` do `byte`: vale o mesmo contrato, o mesmo `encoding=` e os mesmos
erros.

```assinatura
p.decode(encoding: str = "utf-8", errors: str = "strict") -> str
```

| Parâmetro | O que é |
|---|---|
| `encoding` | o codec do texto (padrão `"utf-8"`) |
| `errors` | o que fazer com byte inválido (`"strict"`, `"replace"`, `"ignore"`) |

Os exemplos desta página pressupõem:

```ps contexto
import os
os.writeFile("nota.txt", "olá mundo")
os.writeFile("bin.dat", b"\xff")
```

```ps
import os

p = os.loadFile("nota.txt")   # PoolFile (bytes crois)
texto = p.decode()            # "olá mundo" (str)
```

Byte que não é UTF-8 com `errors="strict"` (o padrão) levanta
`UnicodeDecodeError`, como no `byte.decode`:

```ps
p = os.loadFile("bin.dat")
p.decode("utf-8")
```

```erro
UnicodeDecodeError: 'utf-8' codec can't decode byte 0xff in position 0: invalid start byte
```

---

## Relacionados

- [`os.loadFile()`](../../loadFile/loadFile.md) — `mode="r"` já devolve `str`
- [`PoolFile.bytes()`](../bytes/bytes.md) — os bytes crus
