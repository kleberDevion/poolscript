# `PoolFile.writelines(linhas)`

Escreve cada item da `list` no fim do conteúdo, na ordem. É o
[`.write()`](../write/write.md) aplicado a cada pedaço — nada é acrescentado
entre os itens (quem quer quebra de linha coloca no próprio texto).

```assinatura
f.writelines(linhas) -> Null
```

O argumento tem que ser `list`; outro tipo levanta `TypeError`.

Os exemplos desta página pressupõem:

```ps contexto
import os
os.mkdir("temp_d")
PoolFile f = os.loadFile("temp_d/vazio.txt")
```

---

## Uso

```ps
f.writelines(["um\n", "dois\n", "tres\n"])
f.save()
linhas = os.readFile("temp_d/vazio.txt")
post(linhas)      # um\ndois\ntres\n
```

O conteúdo carregado de um arquivo que ainda não existe no disco é vazio —
`writelines` sobre ele funciona como criar o arquivo do zero (grava com o
`save`). Depois do `close()`, escrever levanta `OSError`.

---

## Relacionados

- [`.write()`](../write/write.md) — um pedaço só
- [`.save()`](../save/save.md) — grava o conteúdo em memória no disco
