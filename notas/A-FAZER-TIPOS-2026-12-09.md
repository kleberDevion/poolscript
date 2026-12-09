# A fazer — tipos, decoradores e `void` (pedido do Kleber, 2026-12-09)

Anotado literalmente do pedido. **Nada disto foi implementado ainda.** A ordem
de execução é a de baixo para cima? Não: a ordem é a listada, e cada item é um
lote próprio, com plano aprovado antes do código (regra de `.claude/CLAUDE.md`).

## 1. Remover apelidos dos tipos primitivos

Saem os nomes alternativos de tipo:

- `String`, `Integer`, `Long`, `Dictionary`, `Object`
- e as variações de caixa: `String`/`string` (quando a grafia certa não for
  uma das duas), `integer`/`Integer`, `dictionary`/`Dictionary`.

Fica só a grafia canônica de cada tipo primitivo. O que sai do reconhecimento
do lexer/parser hoje precisa ser **medido antes** (quantos programas da suíte,
da doc e dos exemplos usam cada alias) — remover apelido sem essa conta quebra
a doc no mesmo commit, e o portão P1 acusa.

## 2. Remover os decoradores

- `@NonNull`
- `@static`

## 3. `static` passa a ser o que diz: valor estático, como em C/C++

Hoje `@static` é decorador de método. O pedido é que `static` seja
armazenamento de verdade — a variável `static` dentro de funct sobrevive entre
chamadas, e o `static` no topo tem o tempo de vida do programa (C/C++).

## 4. Tipos de largura fixa, de 8 a 256 bits

- flutuantes: `flo256_t`, `flo128_t`, `flo64_t`, `flo32_t`, `flo16_t`, `flo8_t`
- inteiros: `int256_t`, `int128_t`, `int64_t`, `int32_t`, `int16_t`, `int8_t`

Cada um com a largura do nome, e o estouro e o sinal definidos (o `int8_t` não
cabe 200; o `flo8_t` não tem a precisão do `flo256_t`). Já existe `gmp` no
motor (`vm/ps_gmp_min.h`) — `int256_t`/`flo256_t` podem usá-lo.

## 5. `void` no lugar de `Null` em funct sem retorno

```pool
void funct main(){
   post("Nao tenho retorno para quem me chama, so imprimo.");
}
```

O especificador de "não devolve nada" passa a ser `void`; `Null` deixa de
carregar esse papel.

---

## Estado do outro lote (organização dos binários)

Concluído e verificado nesta mesma data: os sete executáveis saem em `bin/` —
`pool`, `testar`, `unidade`, `pool-debug`, `pool-asan`, `pool-oom`,
`pool-fuzz` — e nenhum fica na raiz.

Dois defeitos que este lote achou e consertou (ficam aqui porque vieram do
caminho, não do pedido):

- `make pool-debug` respondia "Nada a ser feito" com um `pool-debug` velho na
  raiz: os nomes sem `bin/` viraram `.PHONY` explícitos.
- `make fuzz` nunca compilava nesta máquina: a regra repetia à mão os
  cabeçalhos do mongoc 1.0 e ignorava o `MONGO2_INC` do `pkg-config` (driver
  2.x aqui). Agora há `INC_POOL`, uma lista só, usada pelos dois.

Dependência de ambiente que ficou instalada: `clang` 21 e
`libclang-rt-21-dev`. O pacote do Debian põe as runtimes em `.../lib/linux/`
e o clang procura em `.../lib/x86_64-pc-linux-gnu/`; o symlink
`/usr/lib/llvm-21/lib/clang/21/lib/x86_64-pc-linux-gnu -> linux` foi criado
para o `-fsanitize=fuzzer` linkar. Não há gambiarra no Makefile para isso.
