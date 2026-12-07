# `Process.resize(colunas, linhas)`

Muda o tamanho do **terminal** do processo — só existe com `pty=True`.
Depois de mudar, o filho recebe o aviso e se redesenha (no Windows, é o
pseudoconsole que avisa). Devolve `True`.

```assinatura
p.resize(colunas, linhas) -> bool
```

Colunas e linhas são `int` na faixa `1..65535` — fora dela, `ValueError`;
não inteiro, `TypeError`. Sem `pty=True`, levanta `RuntimeError` ("sem
terminal não há tamanho").

Os exemplos desta página pressupõem:

```ps contexto
import os
```

---

## Uso

```ps sem-rodar: abre o htop num terminal e espera quem usa
p = os.run(["htop"], capture="live", pty=True)
p.resize(120, 40)
```

---

## Relacionados

- [`os.run(..., pty=True)`](../../run/run.md) — o terminal do processo
- [`.read()`](../read/read.md) — ler a saída do terminal
