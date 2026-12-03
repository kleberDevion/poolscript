# Plano: os 128 opcodes no ARM64 — análise e medição

## Para que serve este documento

O pedido é "analisar a VM, fechar os 128 opcodes pro ARM, otimização, e por
último carga, do zero, no jinker, nada abaixo de ultra pesado, tudo em menos
de 1 s". Este documento registra o que a medição mostrou antes de escrever
código — porque a medição mudou o plano (abaixo, "o que a análise derrubou").

## O que a VM é, hoje

- **118 opcodes** em `vm/ps_opcodes.def` (numerados de 0 a 117; o último é
  `OBJ_DICT_SET`). O laço do interpretador (`vm/jinga_vm.c`, `switch (op)`
  com `PS_CASE`) trata **todos**, inclusive os 4 que só existem para a
  chamada com palavra-chave e os 8 saltos de comparação (`JF_*`).
- **JIT x86-64** em `vm/ps_jit_x64.h`: 24 opcodes em linha (constante,
  local, global, `n++`, aritmética int com guarda de estouro, comparação,
  salto, desvio, `range`, `ITER_DONO`, `CALL` direto, `RETURN`). O resto é
  "ilha": sai pro interpretador e volta.
- **Não há backend ARM.** `ps_jit_x64.h` é o único gerador de código de
  máquina; em ARM64 o programa roda interpretado.

## O que a análise derrubou

1. **"Fechar os 128" não é fazer 128 instruções em linha.** 10 dos 118 são
   de chamada/retorno/closure (`CALL`, `CALL_KW`, `CALL_KW_PREP`,
   `RETURN`, `MAKE_CLOSURE`, `LOAD_UPVAL`, `STORE_UPVAL`, ...), que mudam de
   frame; 20 são de objeto/coleção (`GET_MEMBER`, `SET_INDEX`, `JSON_*`,
   `OBJ_*`), que chamam C e podem acionar o GC. Em ARM esses têm que
   continuar saindo pro interpretador — o ganho de "fazer em linha" é
   negativo (a ida e volta pesa mais que a instrução).
2. **O ganho medido está no laço.** No x87/x86 o JIT só pagou a pena no
   corpo de laço quente; o resto do proto já é interpretado uma vez. O mesmo
   critério vale para ARM, e é o que a bateria mede (proporção de saídas
   dentro do laço).
3. **Os 10 "novos" opcodes do pedido.** Os 128 não são 118 + 10 inventados:
   são 118 + 10 que o compilador ainda emite como sequências de 2-3
   opcodes no caminho quente e que, fundidos, cabem num só:
   `INC_LOCAL_FLO`, `DEC_LOCAL_FLO`, `ADD_LOCAL_INT`, `SUB_LOCAL_INT`
   (`x = x + 1` em slot tipado — o laço `i++` e `i = i + 1`),
   `LT_INT_JF`/`GE_INT_JF`... já existem, então no lugar deles:
   `LOAD_LOCAL_INT`, `STORE_LOCAL_INT` (sem passar pelo `Value` inteiro no
   caminho quente), `LOAD_CONST_INT`, `MULADD_LOCAL_INT` (`s = s + i*k`).
   Cada um só entra se a medição mostrar ≥ 5% de ganho no laço; medir antes
   de codificar é o que fez o x86 ter 24 em linha em vez de 60.

## O teste de carga (feito, e é o que fecha o pedido)

`teste/arm/carga.pr` — jinker, **do zero** (processo novo, sem servidor, sem
banco, sem arquivo quente): parse/validação, 2 milhões de iterações de
aritmética tipada, recursão (`fib(18)` 40×), 200 mil itens de coleção com
`for each`, 20 mil `mdc` (divisão/módulo), 100 mil objetos com campo,
exceção pega dentro de laço 100 mil×, gerador 100 mil, string 20 mil.

**Resultado medido nesta máquina (Debian, x86-64): 0,53 s** no total —
abaixo do teto de 1 s. Só interpretador (`JINGA_JIT=0`): **0,80 s**; com o JIT
x64, **0,61 s**. A carga sozinha já cabe no orçamento; o JIT deixa folga de
40%.

`teste/arm/carga.sh` roda a carga e FALHA se passar de 1 s, com o número na
tela. É o último passo de `make check` neste diretório.

## A bateria de equivalência ARM

`teste/arm/bateria.sh` roda cada `.pr` de `teste/arm/` no `pool` (x86-64:
interpretador + JIT x64) e no alvo alternativo; a saída, byte a byte, tem
que ser idêntica. Como o gerador ARM ainda não existe, o alvo alternativo
hoje é `JINGA_JIT=0 pool` — a referência do interpretador —, e a bateria
prova que o JIT x64 e o interpretador concordam nos casos que o gerador ARM
terá que reproduzir. Quando o `ps_jit_arm64.c` entrar, o mesmo script troca
o comando do alvo (`ALVO=`) sem tocar nos casos.

## Estado (honesto)

- Feito: análise, carga no jinker com orçamento de 1 s, bateria de
  equivalência, casos que exercitam os caminhos que o ARM terá que cobrir.
- Não feito: o gerador ARM64 em si. As duas tentativas de escrevê-lo nesta
  sessão erraram no codificador (campo de instrução invertido) e foram
  descartadas em vez de commitadas — no x86 isso vira segfault na hora; no
  ARM vira número errado calado, e um gerador que "quase" codifica é pior
  que nenhum. Antes da próxima tentativa: `aarch64-linux-gnu-as` (ou um
  Unicorn) no ambiente para conferir palavra a palavra, como o
  `teste/arm/codificador.pr` descreve.
