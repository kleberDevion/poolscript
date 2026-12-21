# `PoolFile.readline()`

A próxima linha do conteúdo, **com a quebra** (`\n`) no fim. Avança o
cursor. No fim do conteúdo devolve `b""` (ou `""` em modo texto) — é assim
que se itera linha a linha.

```assinatura
f.readline() -> byte|str
```

```ps contexto
import os
os.mkdir("temp_d")
os.writeFile("temp_d/nota.txt", "primeira linha\nsegunda linha\n")
PoolFile f = os.loadFile("temp_d/nota.txt")
```

---

## Uso

```ps
byte linha = f.readline()
while linha != b"" {
    post(linha.strip().decode())
    linha = f.readline()
}
# primeira linha
# segunda linha
```

O `PoolFile` binário devolve `byte`; o de `open(path, "r")` devolve `str`
(mesmo tipo, modo texto). Depois do `close()`, ler levanta `OSError`.

---

## Relacionados

- [`.read()`](../read/read.md) — `n` bytes, sem respeitar linha
- [`.readlines()`](../readlines/readlines.md) — todas as linhas, numa `list`
- [`.decode()`](../decode/decode.md) — a linha como texto
