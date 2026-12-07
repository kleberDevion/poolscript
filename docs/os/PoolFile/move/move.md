# `PoolFile.move(destino)`

Move o arquivo do disco para `destino` e devolve um `PoolFile` novo, do
lugar para onde foi. Cria as pastas que faltarem no caminho. Dentro do
mesmo sistema de arquivos é `rename` (atômico); entre sistemas diferentes,
copia e apaga a origem.

```assinatura
f.move(destino) -> PoolFile
```

Exige arquivo **fechado** — com o handle aberto, levanta `OSError`.
`destino` que não é `str` levanta `TypeError`.

Os exemplos desta página pressupõem:

```ps contexto
import os
import bytes
os.mkdir("temp_d")
os.mkdir("temp_d/final")
os.writeFile("temp_d/foto.png", bytes.fromhex("89504e470d0a1a0a"))
PoolFile img = os.loadFile("temp_d/foto.png")
```

---

## Uso

```ps
img.close()
novo = img.move("temp_d/final/foto.png")
post(novo.path())     # .../temp_d/final/foto.png
post(img.path())      # o próprio objeto passa a apontar pro destino
```

Origem que não sai do lugar (sem permissão de escrita, no Windows o arquivo
aberto em outro programa) levanta o erro do sistema (`PermissionError`, ...).

---

## Relacionados

- [`.copy()`](../copy/copy.md) — duplica sem mexer no original
- [`.delete()`](../delete/delete.md) — apaga
- [`.close()`](../close/close.md) — o que o `move` exige antes
- [`os.move()`](../../move/move.md) — a versão por caminho, sem carregar o arquivo
