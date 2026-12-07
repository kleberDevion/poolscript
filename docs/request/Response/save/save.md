# `Response.save(caminho)`

Grava o corpo da resposta no disco e devolve um
[`PoolFile`](../../../os/PoolFile/PoolFile.md) **fechado**, com `.name`,
`.size`, `.path()`, `.move()`, `.copy()`, `.delete()` — `.bytes()` lê do
disco só se chamado.

```assinatura
resp.save(caminho=Null) -> PoolFile
```

O corpo **não passa pela memória**: ele já está num arquivo, e o `save`
decide onde ele fica. Corpo em arquivo temporário do motor: **move**
(`rename` atômico; entre sistemas de arquivo, copia e apaga). Corpo que
você pediu com `save=` (ou já salvou antes): **copia** — mover apagaria o
que você pediu explicitamente. Sem corpo, cria o arquivo vazio.

O `caminho` segue a regra da pasta: `"."`, `".."`, terminar em `/` ou ser
um diretório que já existe → o **nome** vem do `.filename` da resposta
(`Content-Disposition` do servidor, ou o fim da URL). Senão, usa o caminho
dado. As pastas que faltarem são criadas.

Os exemplos desta página pressupõem:

```ps contexto
import request
str url = "https://exemplo.com/relatorio.pdf"
```

---

## Uso

```ps sem-rodar: faz pedido HTTP a um servidor de fora
resp = request.get("https://exemplo.com/relatorio.pdf")
arq = resp.save(".")                       # PoolFile — nome vem do servidor
post("salvo:", arq.name, "-", arq.size, "bytes")

arq2 = resp.save("documentos/rel.pdf")     # nome e pasta seus
```

O encadeamento típico — validar o tipo antes de gravar — está em
[`.content_type()`](../content_type/content_type.md).

---

## Relacionados

- [`.content_type()`](../content_type/content_type.md) — validar antes de salvar
- `.content` — os bytes crus, sem gravar
- [`PoolFile`](../../../os/PoolFile/PoolFile.md) — o que o `save` devolve
