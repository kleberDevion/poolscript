## FEITO (2026-12-09): item 1 — apelidos de tipo removidos

Todos os apelidos saíram (`string/String`, `integer/Integer`, `tuple/Tuple`,
`dictionary/Dictionary`, `json/JSON`, `object`, `Long`), com suíte, doc,
exemplos e realce no mesmo lote. Ver `notas/MEDICAO-APELIDOS-2026-12-09.md`
(seção FEITO) para a lista de arquivos e a verificação.

---

# A fazer — tipos, decoradores e `void` (pedido do Kleber, 2026-12-09)

Anotado literalmente do pedido. **O item 1 já está feito** (ver topo). O item 3
foi cancelado por ele. Os itens 2, 4 e 5 seguem abertos. A ordem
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

**MEDIDO em 2026-12-09** — ver `notas/MEDICAO-APELIDOS-2026-12-09.md`. Resumo:
`Object` é o nome canônico (`object` é que é apelido); `json`/`JSON` e
`tuple`/`Tuple` **não estão no pedido literal**; 9 casos da suíte exercitam
apelido e vão quebrar se ele sair sem reescrever; a doc tem 4 pontos
(`md/JINGA-TUDO.md` 275, 316, 351, 695) e `examples/tipos.pr` é a vitrine.
Há 5 perguntas em aberto na medição a responder antes do código.

## 2. Remover os decoradores — FEITO (2026-12-09, 20.0.54)

- `@NonNull` e `@static` saíram do motor, do checador, do editor e da doc.
  A forma colada (`static funct`, `nonnull funct`) é a única; usar o decorador
  dá `NameError: name 'static'/'NonNull' is not defined` na linha do `@`.
  37 casos da suíte foram reescritos, 4 novos medem a remoção, e
  `scripts/gera_realce.pr` + LSP acompanharam.

## 3. ~~`static` passa a ser o que diz~~ — CANCELADO pelo Kleber (2026-12-09)

Decisão dele: "deixa a bosta do static como ta, era pra ser assim". O `static`
**não** é mexido — nem como decorador de método, nem como armazenamento. Não
entra no lote do item 2 além de remover o `@static` decorador, se ele decidir
que sai mesmo.

## 4. Tipos de largura fixa, de 8 a 256 bits — FEITO (2026-12-09, 20.0.55)

- flutuantes: `flo256_t`, `flo128_t`, `flo64_t`, `flo32_t`, `flo16_t`, `flo8_t`
- inteiros: `int256_t`, `int128_t`, `int64_t`, `int32_t`, `int16_t`, `int8_t`

Cada um com a largura do nome, e o estouro e o sinal definidos (o `int8_t` não
cabe 200; o `flo8_t` não tem a precisão do `flo256_t`). Já existe `gmp` no
motor (`vm/ps_gmp_min.h`) — `int256_t`/`flo256_t` podem usá-lo.

Decidido e medido em `notas/PLANO-TIPOS-LARGURA-2026-12-09.md`: `intN_t` =
inteiro com sinal de N bits (faixa `[-2^(N-1), 2^(N-1)-1]`); `floN_t` = ponto
flutuante de N bits de mantissa (a precisão cresce com o nome — é o que o
pedido cobra). O valor continua `int`/`flo`; a largura é a restrição da
declaração, como o `char`. 17 casos na suíte e `examples/largura.pr`.

## 5. `void` no lugar de `Null` em funct sem retorno — FEITO (2026-12-09, 20.0.56)

`void funct` substituiu `Null funct`. O `Null` deixou de ser tipo de retorno e
de variável; quem escreve `Null funct` recebe
`'Null funct' saiu: a funct que nao devolve valor e 'void funct'`. O valor que
uma `void funct` devolve continua sendo `Null` (fim e `return Null`), e o
checador trata `void` como `Null` na análise (`f().foo()` recusado antes de
rodar). 130 casos migrados; `void` não é declarável como variável.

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
