# `Process.write(texto)`

Escreve `texto` na **entrada** do processo filho (o stdin dele). Devolve
quantos bytes foram escritos, como `int`.

```assinatura
p.write(texto) -> int
```

Só existe em processo aberto com `capture="live"` — é o modo que liga os
canais de comunicação. Depois do [`.close()`](../close/close.md), escrever
levanta `RuntimeError` (a entrada já foi fechada). `texto` que não é `str`
levanta `TypeError`; falha de escrita levanta `IOError`.

Os exemplos desta página pressupõem:

```ps contexto
import os
```

---

## Uso

```ps
using os.run(["sort"], capture="live") as p {
    p.write("banana\nabacaxi\n")
    p.close()                    # sem isto o `sort` espera mais entrada
    post(p.read().strip())       # abacaxi\nbanana
}
```

O `using` fecha o processo no fim do bloco; fora dele, feche a entrada com
o [`.close()`](../close/close.md) quando acabar de escrever — o filho só
vê fim de arquivo aí.

---

## Relacionados

- [`.close()`](../close/close.md) — o "acabou a entrada"
- [`.read()`](../read/read.md) — a resposta do filho
- [`os.run()`](../../run/run.md) — os três modos de captura, e quando há Process
