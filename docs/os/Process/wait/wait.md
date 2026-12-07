# `Process.wait()`

Espera o processo filho terminar e devolve o **código de saída**, como
`int`. `0` é sucesso; morto por um **sinal**, o código é `-sinal` — um
`.kill()` (SIGTERM) dá `-15`, um `.kill(9)` dá `-9`.

```assinatura
p.wait() -> int
```

O `wait` **cede enquanto espera**: numa rota do jinker, as outras
requisições continuam sendo atendidas. Chamar de novo devolve o mesmo
código (o fim é guardado). A propriedade `.returncode` confere o filho na
hora, sem esperar — e um `wait()` depois devolve o mesmo número.

Os exemplos desta página pressupõem:

```ps contexto
import os
```

---

## Uso

```ps
p = os.run(["sh", "-c", "sleep 0.1; exit 3"], capture="live")
post(p.wait())          # 3
p2 = os.run(["sleep", "30"], capture="live")
p2.kill()
post(p2.wait())         # -15 — morreu pelo sinal 15
```

---

## Relacionados

- `.returncode` — conferir o código sem esperar
- [`.kill(sinal)`](../kill/kill.md) — matar (e o `-sinal` que vem no wait)
- [`.read()`](../read/read.md) — ler a saída enquanto ele trabalha
