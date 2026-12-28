# `sys.stdin` — entrada padrão

Objeto pra ler da entrada padrão: o programa inteiro, uma quantidade fixa,
uma linha por vez, ou a flag de **fim da entrada** (`is_eof`).
Os exemplos desta página pressupõem:

```ps contexto
import sys
str texto = "oi"
```

---

## Métodos

| Método                | O que faz                                                    |
| --------------------- | ------------------------------------------------------------ |
| `.read(tamanho=Null)` | lê a entrada inteira em `str`, ou até `tamanho` caracteres   |
| `.readline()`         | lê uma linha (sem o `\n`); `Null` no fim da entrada          |
| `.is_eof()`           | `True` quando a entrada já acabou                            |
| `.raw(ligar)`         | liga/desliga o modo cru do terminal (tecla na hora, sem eco) |

---

## Exemplos

```ps
import sys
Linha = sys.stdin.readline()
while Linha != Null {
    post("linha:", Linha)
    Linha = sys.stdin.readline()
}
post("fim:", sys.stdin.is_eof())
```

```entrada
primeira linha
segunda linha
```

`readline()` devolve `Null` no fim da entrada (e `""` para uma linha vazia).
Quando o `readline()` já consumiu tudo, `is_eof()` vira `True` — é o jeito de
distinguir "a entrada acabou" de "não veio nada ainda", que um protocolo por
stdio (ex.: um LSP) precisa.

---

## Relacionados

- [`input()`](../../builtins/input/input.md) — lê uma linha com prompt
- [`sys.stdout`](../stdout/stdout.md) — escrever na saída padrão
