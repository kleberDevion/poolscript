# `s.substr(inicio, tamanho=Null)`
Corta um pedaço da string por **posição de caractere** (UTF-8: `inicio` e `tamanho` contam code points, não bytes).
## Parâmetros
| nome | tipo | default | nota |
|---|---|---|---|
| `inicio` | int | — | posição inicial; negativo conta do fim |
| `tamanho` | int | Null | quantos caracteres pegar; Null = até o fim; negativo vale 0 |
## Retorno
str
## Exemplos
```ps
post("abcdef".substr(1, 3), "abcdef".substr(-2), "abcdef".substr(2))
post("café".substr(1, 1))
```
```saida
bcd ef cdef
a
```
[← índice](../str.md)
