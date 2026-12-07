# `PoolQRCode.make_image(fill_color, back_color, name)`

Gera o PNG do QR code e devolve um
[`QRImage`](../../../qrcode/QRImage/QRImage.md) — a imagem em memória,
com `.name`, `.save()`, `.resize()` e `.to_file()`.

```assinatura
qr.make_image(fill_color=Null, back_color=Null, name=Null) -> QRImage
```

Os defaults são `fill_color="black"`, `back_color="white"`,
`name="qrcode.png"` — todos podem ser omitidos. Os defaults **não**
aparecem em `jinga --metadata`: ele publica os nomes dos parâmetros, mas
não os valores padrão.

Os exemplos desta página pressupõem:

```ps contexto
import qrcode
qr = qrcode.QRCode(version=1, error_correction="L", box_size=10, border=4)
qr.add_data("texto")
```

---

## Uso

```ps
img = qr.make_image()                 # QRImage; o nome padrão é qrcode.png
post(type(img), img.name)             # QRImage qrcode.png

img2 = qr.make_image("darkblue", "white", "pedido42.png")
```

Dado demais pra versão escolhida levanta `RuntimeError` — suba o
`version=` do [`qrcode.QRCode()`](../../../qrcode/qrcode.md) ou deixe o
construtor decidir.

---

## Relacionados

- [`QRImage`](../../../qrcode/QRImage/QRImage.md) — o que devolve
- [`.add_data(...)`](../add_data/add_data.md) — o conteúdo do QR
- [`.clear()`](../clear/clear.md) — esvazia pra recomeçar
