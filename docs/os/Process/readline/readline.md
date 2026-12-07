# `Process.readline()`

Uma **linha** do stdout do filho, com a quebra (`\n`) no fim. Espera só
até a linha chegar — não até o processo acabar. No fim da saída, devolve
`""` — é assim que se itera.

```assinatura
p.readline() -> str
```

Os exemplos desta página pressupõem:

```ps contexto
import os
```

---

## Uso

```ps
p = os.run(["make"], capture="live")
linha = p.readline()
while linha != "" {
    post(linha.strip())
    linha = p.readline()
}
post("terminou com", p.wait())
```

Caractere multibyte que chegar partido entre duas leituras não sai pela
metade, igual no [`.read()`](../read/read.md).

---

## Relacionados

- [`.read(n)`](../read/read.md) — pedaço de até `n` bytes
- [`.wait()`](../wait/wait.md) — o código de saída no fim
