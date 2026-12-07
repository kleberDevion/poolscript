# `PoolFile.readline()`

A próxima linha do conteúdo, **com a quebra** (`\n`) no fim. Avança o
cursor. No fim do conteúdo devolve `""` — é assim que se itera linha a
linha.

```assinatura
f.readline() -> str
```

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
linha = f.readline()
while linha != "" {
    post(linha.strip())
    linha = f.readline()
}
# primeira linha
# segunda linha
```

Depois do `close()`, ler levanta `OSError` (arquivo fechado).

---

## Relacionados

- [`.read()`](../read/read.md) — `n` caracteres, sem respeitar linha
- [`.readlines()`](../readlines/readlines.md) — todas as linhas, numa `list`
