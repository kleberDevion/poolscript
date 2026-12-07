# `Process.read(n)`

Lê até `n` bytes do **stdout** do filho — o que ele já imprimiu até agora.
Não espera o processo terminar: espera só até **chegar** alguma coisa. No
fim da saída, devolve `""`.

```assinatura
p.read(n=4096) -> str
```

O `n` padrão é 4096. Um caractere de vários bytes (acento, ideograma) que
chegar partido entre duas leituras **não sai pela metade**: o `read` guarda
o pedaço e espera o resto.

Os exemplos desta página pressupõem:

```ps contexto
import os
```

---

## Uso

```ps
p = os.run(["sh", "-c", "echo linha1; sleep 0.1; echo linha2"], capture="live")
post(p.read())          # o que já chegou (pode ser só "linha1\n")
post(p.wait())
post(p.read())          # "" — a saída acabou
```

Pra mostrar a saída de um build linha a linha, o
[`.readline()`](../readline/readline.md) é o certo — `read` pega pedaços,
não linhas. O erro do filho sai no outro canal:
[`.read_err()`](../read_err/read_err.md).

---

## Relacionados

- [`.readline()`](../readline/readline.md) — uma linha de cada vez
- [`.read_err(n)`](../read_err/read_err.md) — o stderr
- [`.wait()`](../wait/wait.md) — esperar o fim do processo
