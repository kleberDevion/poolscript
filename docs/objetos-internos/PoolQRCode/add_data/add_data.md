# `PoolQRCode.add_data(data)`

Acrescenta `data` ao conteúdo do QR code. Aceita `str` e `bytes` direto;
`dict`/`list` viram JSON (a mesma regra do `qrcode.gen`); qualquer outro
valor vira texto. Dá pra chamar mais de uma vez — os pedaços se juntam.

```assinatura
qr.add_data(data) -> Null
```

`PoolQRCode` é o tipo do construtor que `qrcode.QRCode()` devolve —
`type()` dele é `PoolQRCode`, não `QRCode`.

Os exemplos desta página pressupõem:

```ps contexto
import qrcode
qr = qrcode.QRCode(version=1, error_correction="L", box_size=10, border=4)
```

---

## Uso

```ps
qr.add_data("https://meusite.com")
qr.add_data("/pedido/42")        # junta: "https://meusite.com/pedido/42"

qr2 = qrcode.QRCode()
qr2.add_data({"pedido": 42, "mesa": 7})    # dict vira JSON
```

O conteúdo fica em memória até o
[`.make_image()`](../make_image/make_image.md) gerar o PNG — e o
[`.clear()`](../clear/clear.md) descarta.

---

## Relacionados

- [`.make(fit)`](../make/make.md) — valida que os dados cabem num QR
- [`.make_image(...)`](../make_image/make_image.md) — gera a imagem
- [`.clear()`](../clear/clear.md) — esvazia o conteúdo
- [`qrcode.gen()`](../../../qrcode/gen/gen.md) — o caminho de uma chamada só
