# `PoolFile.bytes()`

O conteúdo do arquivo como `byte` — o formato cru, pra enviar por rede,
gravar com outro nome ou medir.

```assinatura
f.bytes() -> byte
```

No `PoolFile` vindo do [`os.loadFile()`](../../loadFile/loadFile.md) é o
conteúdo que já estava em memória. Num arquivo **aberto** pelo
[`open()`](../../../builtins/open/open.md) (o mesmo tipo), lê do disco na
hora — com o que ainda está no buffer de escrita escoado antes.

Os exemplos desta página pressupõem:

```ps contexto
import os
import bytes
os.mkdir("temp_d")
os.writeFile("temp_d/logo.png", bytes.fromhex("89504e470d0a1a0a"))
PoolFile img = os.loadFile("temp_d/logo.png")
```

---

## Uso

```ps
dados = img.bytes()
post(len(dados))            # 8
post(dados[0:4])            # b"\x89PNG" — assinatura de PNG de verdade
```

Depois de um `write`, os bytes devolvidos já incluem o que foi acrescentado.
O conteúdo continua acessível mesmo depois do
[`.close()`](../close/close.md) — fechar não joga nada fora.

---

## Relacionados

- [`.read()`](../read/read.md) — o conteúdo como texto, por partes
- [`.size`](../PoolFile.md) — só o tamanho, sem copiar o conteúdo
- [`.save()`](../save/save.md) — grava o conteúdo no disco
