# `PoolFile.path()`

O caminho absoluto do arquivo no disco, como `str`.

```assinatura
f.path() -> str
```

---

## Uso

```ps
import os
os.mkdir("temp_d")
os.writeFile("temp_d/nota.txt", "oi")
PoolFile f = os.loadFile("temp_d/nota.txt")
post(f.path())     # /home/.../temp_d/nota.txt — absoluto, independente do cwd
```

`path()` resolve na hora: depois de um
[`.move()`](../move/move.md), devolve o caminho novo. Quem quer o nome só
(`"nota.txt"`) usa a propriedade `.name`; o caminho relativo de onde veio,
o objeto não guarda.

---

## Relacionados

- `.name` / `.ext` / `.size` — as outras propriedades do arquivo
- [`.move()`](../move/move.md) — muda o caminho que `path()` devolve
