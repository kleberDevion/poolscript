# `PoolFile.read(n)`

Lê o conteúdo a partir da posição do cursor. Sem `n` (ou `n=-1`), lê tudo
o que falta; com `n`, no máximo `n` **bytes**. Cada leitura **avança o
cursor**: a próxima continua de onde esta parou.

```assinatura
f.read(n=-1) -> byte|str
```

`PoolFile` é binário: devolve `byte` (o conteúdo cru). O `PoolFile` vindo de
`open(path, "r")` é o mesmo tipo com o modo texto — esse devolve `str`. Para
texto a partir de um `PoolFile` binário, use `.decode()`.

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
post(f.read())        # b'primeira linha\nsegunda linha\n' — cursor no fim
f2 = os.loadFile("temp_d/nota.txt")
post(f2.read(6))      # b'primeir' — os 6 primeiros bytes
post(f2.read(6))      # b'a linha' — continua de onde parou
post(f2.read())       # o que sobrou, até o fim

t = os.loadFile("temp_d/nota.txt")
post(t.read().decode())   # "primeira linha\nsegunda linha\n" — texto
```

Depois do `close()`, ler levanta `OSError` (arquivo fechado). `n` que não
é `int` levanta `TypeError`.

---

## Relacionados

- [`.readline()`](../readline/readline.md) — a próxima **linha**, não `n` bytes
- [`.readlines()`](../readlines/readlines.md) — todas as linhas de uma vez
- [`.bytes()`](../bytes/bytes.md) — os bytes crus do conteúdo inteiro, sem cursor
- [`.decode()`](../decode/decode.md) — os bytes como texto (`str`)
- [`.close()`](../close/close.md) — fecha; depois dele `read` não vale
