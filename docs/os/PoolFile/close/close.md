# `PoolFile.close()`

Fecha o arquivo. Depois dele, `read`, `readline`, `readlines` e `write`
levantam `OSError` (arquivo fechado). `move` e `delete` também exigem
fechado.

```assinatura
f.close() -> Null
```

O que o `close` **não** faz: jogar fora o conteúdo. Os bytes continuam
acessíveis por [`.bytes()`](../bytes/bytes.md) e graváveis por
[`.save()`](../save/save.md).

---

## Uso

```ps
import os
os.mkdir("temp_d")
os.writeFile("temp_d/nota.txt", "oi")
PoolFile f = os.loadFile("temp_d/nota.txt")
f.close()
post(f.bytes())     # b"oi" — o conteúdo continua acessível
```

O [`using`](../../../linguagem/04-variaveis-escopo-atribuicao.md#48-using--fechamento-automático-de-recurso)
fecha sozinho no fim do bloco — fechar na mão só é preciso fora dele.

---

## Relacionados

- [`.read()`](../read/read.md) / [`.write()`](../write/write.md) — o que para de valer depois do close
- [`.bytes()`](../bytes/bytes.md) — segue acessível depois do close
- [`.save()`](../save/save.md) — grava o conteúdo mesmo fechado
