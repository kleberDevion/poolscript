# `Process.kill(sinal)`

Manda um **sinal** pro processo filho. Devolve `True` se o sinal saiu;
`False` se o filho já tinha terminado (não é erro).

```assinatura
p.kill(sinal=15) -> bool
```

O padrão é `15` (SIGTERM). O sinal tem que estar na faixa `0..64` —
fora dela, `ValueError`; não inteiro, `TypeError`. O `kill(0)` não mata
ninguém: só pergunta se o processo ainda existe.

Os exemplos desta página pressupõem:

```ps contexto
import os
```

---

## Uso

```ps
p = os.run(["sleep", "30"], capture="live")
post(p.kill())          # True — SIGTERM
post(p.wait())          # -15: morreu pelo sinal 15

p2 = os.run(["sleep", "30"], capture="live")
p2.kill(9)              # SIGKILL, não tem como ignorar
post(p2.wait())         # -9
```

No **Windows** não existe sinal: lá todo `kill(sinal)` encerra o processo,
e o código de saída continua sendo `-sinal` — `p.kill()` dá `-15` do
mesmo jeito.

---

## Relacionados

- [`.wait()`](../wait/wait.md) — o código de saída depois do kill
- `.returncode` — conferir sem esperar
- [`.close()`](../close/close.md) — fechar canais não mata o filho
