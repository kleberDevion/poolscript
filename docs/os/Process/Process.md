# `Process` — o processo filho vivo

O que `os.run(args, capture="live")` devolve: o processo em si, ainda rodando.
Serve pra escrever na entrada dele, ler a saída **enquanto** ele trabalha,
esperar o código de saída e matar.

```ps
import os

p = os.run(["jinga", "prog.pr"], capture="live")
```

Os outros dois modos do [`os.run`](../run/run.md) não fazem isso: `capture=False`
dispara e esquece, `capture=True` só devolve o texto no fim.

Os exemplos desta página pressupõem:

```ps contexto
import os
```

---

## Membros

| Membro | Devolve | O que faz |
|---|---|---|
| `p.pid` | `int` | o PID do filho (campo, sem parênteses) |
| `p.returncode` | `Null` \| `int` | `Null` enquanto roda; depois, o código de saída (conferido na hora, sem esperar) |
| [`p.write(texto)`](write/write.md) | `int` | escreve no stdin do filho; devolve quantos bytes foram |
| [`p.close()`](close/close.md) | `bool` | fecha a entrada: o filho vê fim de arquivo |
| [`p.read(n=4096)`](read/read.md) | `str` | até `n` bytes do que o filho já imprimiu |
| [`p.readline()`](readline/readline.md) | `str` | uma linha do stdout, com a quebra |
| [`p.read_err(n=4096)`](read_err/read_err.md) | `str` | o mesmo, do stderr |
| [`p.wait()`](wait/wait.md) | `int` | espera o filho terminar e devolve o código |
| [`p.kill(sinal=15)`](kill/kill.md) | `bool` | manda um sinal (15 = SIGTERM, 9 = SIGKILL) |
| [`p.resize(colunas, linhas)`](resize/resize.md) | `bool` | muda o tamanho do terminal (só com `pty=True`) |

---

## Ler enquanto roda

`read` e `readline` esperam só até **chegar** alguma coisa — não até o processo
acabar. É o que permite mostrar a saída de um build linha a linha:

```ps
p = os.run(["make"], capture="live")
linha = p.readline()
while linha != "" {
    post(linha.strip())
    linha = p.readline()
}
post("terminou com", p.wait())
```

No fim da saída, `read` e `readline` devolvem `""` — é assim que se sabe que
acabou.

Um caractere de vários bytes (acento, ideograma) que chegar partido entre duas
leituras **não sai pela metade**: o `read` guarda o pedaço e espera o resto.

## Escrever na entrada

```ps
using os.run(["sort"], capture="live") as p {
    p.write("banana\nabacaxi\n")
    p.close()                    # sem isto o `sort` espera mais entrada
    post(p.read().strip())
}
```

`close()` é o que diz "acabou a entrada". Com `pty=True` ele manda o caractere
de fim (o mesmo `Ctrl+D` do teclado; no Windows, `Ctrl+Z` e Enter, o fim do
teclado de lá) e o canal continua aberto pra leitura.

## Esperar, matar e o código

```ps
p = os.run(["sleep", "30"], capture="live")
post(p.returncode)     # Null — ainda roda
p.kill()               # SIGTERM
post(p.wait())         # -15: morreu pelo sinal 15
```

O código de saída é o número que o programa devolveu (`0` é sucesso). Quando
ele morre por um **sinal**, o código é `-sinal` — `p.kill()` dá `-15`, e
`p.kill(9)` dá `-9`.

O Windows não tem sinal: lá todo `kill(sinal)` encerra o processo, e o código
continua sendo `-sinal` (`p.kill()` dá `-15` do mesmo jeito). `kill(0)` só
pergunta se ele ainda existe.

`wait()` cede enquanto espera: numa rota do jinker, as outras requisições
continuam sendo atendidas.

O `returncode` confere o filho na hora em que é lido, sem esperar: dá pra
acompanhar o fim sem travar no `wait()`, e o `wait()` depois devolve o mesmo
código.

```ps
import os

Object p = os.run(["sh", "-c", "exit 3"], capture="live")
while p.returncode == Null {
    sleep(0.01)
}
post(p.returncode, p.wait())
```

```saida
3 3
```

## Terminal (`pty=True`)

```ps sem-rodar: abre o htop num terminal e espera quem usa
p = os.run(["htop"], capture="live", pty=True)
p.resize(120, 40)
```

`resize` só existe com terminal; sem `pty` ele levanta `RuntimeError`. Depois
de mudar o tamanho, o filho recebe o aviso e se redesenha (no Windows, é o
pseudoconsole que avisa).

---

## Fim de vida

Os canais fecham sozinhos quando o objeto é coletado, e o `using` os fecha no
fim do bloco. O filho **não** é morto junto: se ele ainda estiver rodando, seu
código de saída é recolhido pelo motor quando ele terminar, sem virar zumbi.
Com `pty=True`, fechar é fechar o terminal, e o filho perde a sessão (o mesmo
nos três sistemas).

---

## Relacionados

- [`os.run()`](../run/run.md) — quem cria o processo
- [`os.cmd()`](../cmd/cmd.md) — a forma com shell, que sempre espera
