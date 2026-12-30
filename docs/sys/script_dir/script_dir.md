# `sys.script_dir`

O **diretório absoluto** do arquivo `.pr` que está rodando — a pasta de onde
os imports relativos e os arquivos do projeto saem. É a mesma pasta que o
import usa (`os.pathFolder` do `sys.argv[0]`, mas já normalizada).

```assinatura
sys.script_dir -> str
```

| Retorno                     | Quando                                               |
| --------------------------- | ---------------------------------------------------- |
| caminho absoluto            | rodando um arquivo `.pr` (o mesmo dir de `__file__`) |
| `""` (o diretório corrente) | `pool -e` / stdin, quando não há arquivo             |

---

## Uso

```ps
import sys
# rodando `/proj/app/main.pr`, sys.script_dir é "/proj/app"
base_dir = sys.script_dir
dados = base_dir + "/dados.json"
```

Vale também o `__file__` (o caminho absoluto do arquivo que está rodando),
que é o que o `sys.script_dir` usa:

```ps
import sys
post(__file__)          # "/proj/app/main.pr"
post(sys.script_dir)    # "/proj/app"
```

---

## Relacionados

- [`sys.argv`](../argv/argv.md) — o que o programa recebeu na linha de comando
- [`sys.executable`](../sys.md) — o caminho do binário `jinga` que está rodando
