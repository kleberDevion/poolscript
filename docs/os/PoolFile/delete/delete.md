# `PoolFile.delete()`

Apaga o arquivo do disco. Devolve `True` quando o arquivo saiu — ou já
não existia (isso **não** é erro).

```assinatura
f.delete() -> bool
```

Exige arquivo **fechado** — com o handle aberto, levanta `OSError`. O que
existe e não sai (pasta sem permissão de escrita; no Windows, o arquivo
aberto em outro programa) levanta `PermissionError`.

Os exemplos desta página pressupõem:

```ps contexto
import os
import bytes
os.mkdir("temp_d")
os.writeFile("temp_d/sobra.png", bytes.fromhex("89504e470d0a1a0a"))
PoolFile img = os.loadFile("temp_d/sobra.png")
```

---

## Uso

```ps
img.close()
post(img.delete())     # True — e o arquivo sai do disco
post(img.delete())     # True de novo — já apagado não é erro
```

---

## Relacionados

- [`.move()`](../move/move.md) — desloca em vez de apagar
- [`.close()`](../close/close.md) — o que o `delete` exige antes
