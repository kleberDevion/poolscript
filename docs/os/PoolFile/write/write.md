# `PoolFile.write(conteudo)`

Acrescenta `conteudo` **no fim** do que já está em memória (o cursor de
leitura não interfere — escrita sempre é no fim). Aceita `str` e `bytes`;
outro tipo levanta `TypeError`.

```assinatura
f.write(conteudo) -> int
```

O `int` devolvido é quantos bytes foram escritos.

Os exemplos desta página pressupõem:

```ps contexto
import os
os.mkdir("temp_d")
os.writeFile("temp_d/nota.txt", "base\n")
PoolFile f = os.loadFile("temp_d/nota.txt")
```

---

## Uso

```ps
n = f.write("acrescentado\n")     # devolve 14 — quantos bytes entraram
post(n)
post(f.read())                    # "base\nacrescentado\n"
```

O que foi escrito fica **em memória** — pra passar pro disco, é o
[`.save()`](../save/save.md) que grava. Depois do `close()`, escrever
levanta `OSError`.

---

## Relacionados

- [`.writelines()`](../writelines/writelines.md) — o mesmo, pra uma `list` de pedaços
- [`.save()`](../save/save.md) — grava o conteúdo em memória no disco
- [`.bytes()`](../bytes/bytes.md) — vê o conteúdo como está agora
