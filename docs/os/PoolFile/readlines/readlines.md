# `PoolFile.readlines()`

Todas as linhas que faltam, numa `list` — cada item com a quebra (`\n`) no
fim. Consome o conteúdo até o fim: depois dela, `read` e `readline` voltam
vazio.

```assinatura
f.readlines() -> list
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
linhas = f.readlines()
post(len(linhas))             # 2
post(linhas[0].strip().decode())   # primeira linha
post(f.readline())            # b'' — o conteúdo já foi consumido
```

Os itens são `byte` no `PoolFile` binário (e `str` no de `open(..., "r")`).
Arquivo vazio devolve `[]`. Depois do `close()`, ler levanta `OSError`.

---

## Relacionados

- [`.readline()`](../readline/readline.md) — uma linha por vez
- [`.read()`](../read/read.md) — o conteúdo cru, sem dividir
- [`.decode()`](../decode/decode.md) — o texto dos bytes
