# `QRPoolFile.bytes()`

Os bytes do PNG do QR code, como `byte` — a imagem em memória, pra servir
numa resposta HTTP ou gravar onde você quiser.

```assinatura
arquivo.bytes() -> byte
```

`QRPoolFile` é o tipo do arquivo de QR **em memória**: o que
[`qrcode.gen()`](../../../qrcode/gen/gen.md) devolve quando `save=` não é
fornecido. Quem gera com `save=`, recebe um
[`PoolFile`](../../../os/PoolFile/PoolFile.md) do disco — outro tipo.

Os exemplos desta página pressupõem:

```ps contexto
import qrcode
QRPoolFile arquivo = qrcode.gen("https://meusite.com")
```

---

## Uso

```ps
dados = arquivo.bytes()
post(arquivo.name, len(dados))     # qrcode.png <tamanho do PNG>
```

---

## Relacionados

- [`.save(caminho)`](../save/save.md) — grava o PNG no disco
- [`.name`](../../QRPoolFile.md) / `.ext` / `.size` — as propriedades
- [`qrcode.gen()`](../../../qrcode/gen/gen.md) — quem devolve o `QRPoolFile`
