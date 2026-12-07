# `PoolQRCode.make(fit)`

Valida que os dados acumulados cabem em algum QR code — os dados estouram
a versão 40, levanta `RuntimeError`. Não gera imagem: quem produz o PNG é
o [`.make_image()`](../make_image/make_image.md).

```assinatura
qr.make(fit=Null) -> Null
```

Todos os parâmetros podem ser omitidos — `qr.make()` sem argumento
funciona. Os defaults **não** aparecem em `jinga --metadata`: ele publica
os nomes dos parâmetros, mas não os valores padrão.

Os exemplos desta página pressupõem:

```ps contexto
import qrcode
qr = qrcode.QRCode()
qr.add_data("texto")
```

---

## Uso

```ps
qr.make()          # valida; não devolve nada
```

Na prática, `make_image` já valida de novo — `make` separado só é preciso
quando você quer falhar antes de montar a imagem.

---

## Relacionados

- [`.make_image(...)`](../make_image/make_image.md) — gera o PNG (e valida)
- [`.add_data(data)`](../add_data/add_data.md) — o que é validado
