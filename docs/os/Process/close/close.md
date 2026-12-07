# `Process.close()`

Fecha a **entrada** do processo filho — é o que diz "acabou o que eu tinha
pra escrever". Devolve `True`.

```assinatura
p.close() -> bool
```

Sem terminal (`pty=False`), é fechamento de verdade: o filho vê fim de
arquivo no stdin. Com `pty=True`, manda o caractere de fim de entrada — o
mesmo `Ctrl+D` do teclado (no Windows, `Ctrl+Z` e Enter) — e o canal
continua aberto pra leitura. Chamar de novo não é erro.

Os exemplos desta página pressupõem:

```ps contexto
import os
```

---

## Uso

```ps
using os.run(["sort"], capture="live") as p {
    p.write("banana\nabacaxi\n")
    p.close()                    # o `sort` pode processar e terminar
    post(p.read().strip())
}
```

Processo que só termina quando a entrada acaba (`sort`, `wc`, um programa
que lê o teclado) **trava esperando** quem esquece o `close`.

---

## Relacionados

- [`.write()`](../write/write.md) — o que se escreve antes do close
- [`.read()`](../read/read.md) — ler a saída depois
- [`Process`](../Process.md) — os canais fecham sozinhos no fim da vida do objeto
