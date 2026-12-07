# `PoolQRCode.clear()`

Descarta o conteúdo acumulado — o construtor volta a estar vazio, pra
reusar o mesmo `PoolQRCode` com dados novos.

```assinatura
qr.clear() -> Null
```

Os exemplos desta página pressupõem:

```ps contexto
import qrcode
qr = qrcode.QRCode()
qr.add_data("antigo")
```

---

## Uso

```ps
qr.clear()
qr.add_data("novo")
img = qr.make_image()      # só "novo" entra no QR
```

---

## Relacionados

- [`.add_data(data)`](../add_data/add_data.md) — o que o `clear` zera
- [`.make_image(...)`](../make_image/make_image.md) — gera a imagem
