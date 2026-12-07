# `Process.read_err(n)`

O mesmo [`.read(n)`](../read/read.md), do **stderr** do filho — até `n`
bytes do que ele já errou até agora, `""` no fim.

```assinatura
p.read_err(n=4096) -> str
```

Com `pty=True` não existe canal separado: o terminal tem um só, e o stderr
do filho já chegou junto no `.read`. Nesse caso `read_err` devolve `""`.

Os exemplos desta página pressupõem:

```ps contexto
import os
```

---

## Uso

```ps
p = os.run(["sh", "-c", "echo ok; echo ruim >&2"], capture="live")
post(p.read().strip())        # ok
post(p.read_err().strip())    # ruim
post(p.wait())
```

Os dois canais precisam ser lidos **juntos**: cano que ninguém lê enche, e
o filho trava na escrita.

---

## Relacionados

- [`.read(n)`](../read/read.md) — o stdout
- [`.readline()`](../readline/readline.md) — linha do stdout
