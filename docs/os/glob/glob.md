# `os.glob(pattern)`

Lista os **caminhos** que casam um padrão glob — `*`, `?`, `[...]` e `{a,b}`.
Devolve uma lista de `str` em **ordem determinística** (`strcmp`), sem
distinguir arquivo de pasta.

```assinatura
os.glob(pattern: str) -> list
```

| Parâmetro | Tipo  | O que é                                                    |
| --------- | ----- | ---------------------------------------------------------- |
| `pattern` | `str` | padrão de caminho, relativo ao diretório atual ou absoluto |

---

## Exemplos

```ps
import os
post(os.glob("docs/os/*.md"))
hot = os.glob("app/**/*.{pr,fhx}")      # `{a,b}` alterna
nada = os.glob("nao_existe_*.txt")      # padrão sem casa -> []
```

---

## Relacionados

- [`os.ls(path)`](../ls/ls.md) — lista uma pasta com nome, tipo e tamanho
- [`os.exists(path)`](../exists/exists.md) — conferir um caminho específico
