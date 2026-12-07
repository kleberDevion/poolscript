# `PoolFile.read(n)`

Lê o conteúdo a partir da posição do cursor. Sem `n` (ou `n=-1`), lê tudo
o que falta; com `n`, no máximo `n` caracteres. Cada leitura **avanca o
cursor**: a próxima continua de onde esta parou.

```assinatura
f.read(n=-1) -> str|byte
```

Texto devolve `str`; conteúdo binário devolve `byte`.

Os exemplos desta página pressupõem:

```ps contexto
import os
os.mkdir("temp_d")
os.writeFile("temp_d/nota.txt", "primeira linha\nsegunda linha\n")
PoolFile f = os.loadFile("temp_d/nota.txt")
```

---

## Uso

```ps
post(f.read())        # "primeira linha\nsegunda linha\n" — cursor no fim
f2 = os.loadFile("temp_d/nota.txt")
post(f2.read(6))      # "primeir" — as 6 primeiras
post(f2.read(6))      # "a linha" — continua de onde parou
post(f2.read())       # o que sobrou, até o fim
```

Depois do `close()`, ler levanta `OSError` (arquivo fechado). `n` que não
é `int` levanta `TypeError`.

---

## Relacionados

- [`.readline()`](../readline/readline.md) — a próxima **linha**, não `n` caracteres
- [`.readlines()`](../readlines/readlines.md) — todas as linhas de uma vez
- [`.bytes()`](../bytes/bytes.md) — os bytes crus do conteúdo inteiro, sem cursor
- [`.close()`](../close/close.md) — fecha; depois dele `read` não vale
