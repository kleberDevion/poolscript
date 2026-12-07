# `PoolFile.copy(destino)`

Copia o arquivo para `destino` e devolve um `PoolFile` novo, da cópia. O
original fica onde está. Cria as pastas que faltarem no caminho.

```assinatura
f.copy(destino) -> PoolFile
```

Diferente do [`.move()`](../move/move.md), **vale com o handle aberto** —
o que está no buffer de escrita é escoado antes da cópia, pra ela não sair
truncada.

Os exemplos desta página pressupõem:

```ps contexto
import os
import bytes
os.mkdir("temp_d")
os.mkdir("temp_d/backup")
os.writeFile("temp_d/foto.png", bytes.fromhex("89504e470d0a1a0a"))
PoolFile img = os.loadFile("temp_d/foto.png")
```

---

## Uso

```ps
copia = img.copy("temp_d/backup/foto.png")
post(copia.path())     # .../temp_d/backup/foto.png
post(img.path())       # o original continua onde estava
```

Falha de cópia (sem permissão, destino inválido) levanta o erro do sistema.

---

## Relacionados

- [`.move()`](../move/move.md) — desloca em vez de duplicar
- [`.delete()`](../delete/delete.md) — apaga a cópia quando não serve mais
- [`os.copy()`](../../copy/copy.md) — a versão por caminho, sem carregar o arquivo
