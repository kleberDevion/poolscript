# `os.loadFile(path, mode=Null)`

Lê um arquivo e devolve o conteúdo: **sem `mode` é o binário cru**, um
[`PoolFile`](../PoolFile/PoolFile.md) — o `.decode()` dele vira `str`. JSON
vira dict/lista, CSV vira lista de dicts, e `mode="r"` devolve o texto.

```assinatura
os.loadFile(path: str, mode: str = Null) -> str | dict | list | PoolFile
```

| Parâmetro | O que é |
|---|---|
| `path` | nome/caminho do arquivo (buscado a partir da pasta do `.pr` e do cwd) |
| `mode` | `"r"` (texto) ou `"rb"` (`PoolFile`). Omitido = `PoolFile`, exceto `.json`/`.csv` |

Os exemplos desta página pressupõem estes arquivos (os binários com o começo
de um arquivo de verdade: o zip do `.xlsm`, o PNG e o PDF):

```ps contexto
import os
import bytes
os.writeFile("planilha.xlsm", bytes.fromhex("504b030414000000080000"))
os.writeFile("dump", bytes.fromhex("0001020304"))
os.writeFile("logo.png", bytes.fromhex("89504e470d0a1a0a0000000d49484452"))
os.writeFile("relatorio.pdf", bytes.fromhex("255044462d312e340a25e2e3cfd30a0000"))
os.writeFile("config.json", "{\"versao\": \"1.2\", \"destinatario\": \"ana@exemplo.com\"}")
os.writeFile("dados.csv", "nome,idade\nana,30\nbia,25\n")
os.writeFile("leiame.txt", "Leia-me antes de instalar.")
```

---

## `mode` manda, e não existe extensão proibida

Com `mode`, o arquivo abre do jeito que você pediu, **seja qual for o nome
dele**:

- **`"rb"`** — devolve `PoolFile`. Qualquer caminho: `.xlsm`, `.7z`, `.tar`,
  `.parquet`, arquivo sem extensão nenhuma.
- **`"r"`** — devolve o texto. Também em qualquer caminho.

```ps
import os

a = os.loadFile("planilha.xlsm", mode="rb")   # PoolFile
b = os.loadFile("dump", mode="rb")            # sem extensão: PoolFile
c = os.loadFile("logo.png", mode="r")         # UnicodeDecodeError: o PNG não é UTF-8
```

> **Isto mudou na versão 15.90.14.** Havia uma lista fixa de doze extensões
> binárias, e pedir `mode="rb"` fora dela era recusado com
> `TypeError: loadFile: mode='rb' nao aceita extensao '.xlsm'`. A lista saiu: a
> linguagem não tem tipos de arquivo que se recusa a abrir.

---

## Sem `mode`, o conteúdo é binário (`PoolFile`)

Omitindo o `mode`, o arquivo vem **cru**, em bytes: um
[`PoolFile`](../PoolFile/PoolFile.md). Para texto, use `mode="r"` ou
`.decode()` no `PoolFile` (o mesmo `decode` do `byte`, com `encoding=`). O
único atalho é o nome do arquivo: `.json` e `.csv` são parseados direto.

| Arquivo | Devolve |
|---|---|
| termina em `.json` | dict ou lista (JSON parseado) |
| termina em `.csv` | lista de dicts (cabeçalho = chaves), como o `csv.DictReader` do Python: linha vazia não é registro |
| qualquer outro, com `mode="r"` | `str` (o texto, em UTF-8; o que não é sai como `UnicodeDecodeError`) |
| qualquer outro, sem `mode` | [`PoolFile`](../PoolFile/PoolFile.md) (os bytes crus) |

```ps
import os
config = os.loadFile("config.json")     # dict → config["versao"]
tabela = os.loadFile("dados.csv")       # lista de dicts
img    = os.loadFile("logo.png")        # PoolFile (binário, como sempre)
texto  = os.loadFile("leiame.txt").decode()   # str (via decode)
texto2 = os.loadFile("leiame.txt", mode="r")  # str (via mode)
```

---

## Erros

**Não é charset.** Passar um nome de codificação no `mode` é erro, e a mensagem
diz onde ele vale:

```ps
os.loadFile("legado.csv", mode="latin-1")
```

```erro
ValueError: loadFile: 'latin-1' e um charset, o 2 argumento e o mode ('r' ou 'rb'). Pra ler com charset: os.readFile(path, encoding="latin-1")
```

Valor que não é modo nem charset:

```ps
os.loadFile("x.txt", mode="xyz")
```

```erro
ValueError: loadFile: 'xyz' nao e um mode valido — use 'r' ou 'rb'
```

Arquivo inexistente é `FileNotFoundError`, que a árvore de exceções põe sob
`OSError` — `catch (OSError e)` pega.

---

## Exemplo: config + envio de arquivo

```ps
import os
import mail

# JSON vira dict direto
cfg = os.loadFile("config.json")
post(cfg["destinatario"])

# binário vira PoolFile, pronto pra anexar
pdf = os.loadFile("relatorio.pdf")       # PoolFile
```

```saida
ana@exemplo.com
```

---

## Relacionados

- [`PoolFile`](../PoolFile/PoolFile.md) — o tipo devolvido pra binários
- [`pathFile`](../pathFile/pathFile.md) — só o caminho, sem ler o conteúdo
- [`exists`](../exists/exists.md) — checar antes de carregar
