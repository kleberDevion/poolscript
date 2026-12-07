# `PoolFile.save(caminho)`

Grava o conteúdo que está **em memória** no disco e devolve um `PoolFile`
novo, do arquivo gravado. Sem `caminho` (ou `Null`), salva na pasta do
script em execução, com o próprio `.name`; com `caminho`, salva lá —
criando as pastas que faltarem.

```assinatura
f.save(caminho=Null) -> PoolFile
```

Pra que serve: o `PoolFile` que veio de uma lib (download, geração de
imagem/QR...) ainda não existe no disco — o `save` materializa. E um
`write`/`writelines` só muda a memória; é o `save` que persiste.

Os exemplos desta página pressupõem:

```ps contexto
import os
os.mkdir("temp_d")
os.writeFile("temp_d/nota.pdf", "conteudo")
PoolFile arq = os.loadFile("temp_d/nota.pdf")
```

---

## Uso

```ps
novo = arq.save()                       # na pasta do .pr, como "nota.pdf"
outro = arq.save("saida/nota.pdf")      # cria "saida/" se faltar
post(novo.path())
```

Caminho maior que o limite do sistema levanta `OSError` antes de gravar em
lugar nenhum; falha de escrita (disco, permissão) levanta o erro do sistema
(`PermissionError`, ...).

---

## Relacionados

- [`.move()`](../move/move.md) — desloca o arquivo, sem reler o conteúdo
- [`.copy()`](../copy/copy.md) — duplica
- [`os.loadFile()`](../../loadFile/loadFile.md) — quem entrega o `PoolFile`
