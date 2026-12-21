# `QRPoolFile.save(caminho)`

Grava o PNG no disco e devolve o próprio `QRPoolFile`. O parâmetro se
chama `caminho`, não `path`.

```assinatura
arquivo.save(caminho) -> QRPoolFile
```

Se `caminho` for uma pasta (`"."`, `".."`, termina em `/` ou já existe
como diretório), o nome vem do `.name` do arquivo. **Não cria a pasta
pai** — diretório que falta é erro, igual ao `qrcode.gen(save=...)`.
`caminho` que não é `str` levanta `TypeError`; falha de gravação levanta o
erro do sistema.

Os exemplos desta página pressupõem:

```ps contexto
import qrcode
import os
os.mkdir("qrcodes")
QRPoolFile arquivo = qrcode.gen("https://meusite.com")
```

---

## Uso

```ps
arquivo.save("qrcodes/")          # usa arquivo.name — a pasta tem que existir
arquivo.save("qrcodes/site.png")  # nome e pasta sua (pasta existente)
```

O nome pode ser customizado na origem, com
[`qrcode.gen(data, name="meu.png")`](../../../qrcode/gen/gen.md).

---

## Relacionados

- [`.bytes()`](../bytes/bytes.md) — o PNG sem gravar
- [`qrcode.gen()`](../../../qrcode/gen/gen.md) — quem devolve o `QRPoolFile`
