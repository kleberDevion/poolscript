# Tipos de largura fixa (item 4) — decisões e plano

Pedido: `int8_t`…`int256_t` e `flo8_t`…`flo256_t`, "cada um com a largura do
nome, e o estouro e o sinal definidos". O Kleber respondeu **"deve ser
exato"** e delegou o resto ("não vou dar mais decisões"). As decisões abaixo
são minhas, com o critério escrito ao lado de cada uma — e cada uma vira um
caso na suíte.

## O que o motor já tem (medido)

- `Value` = `{t; union{int64_t i; double d; …}}`. O `int` é **i64**, e o que
  não cabe vira `OBJ_BIGINT` (mpz, em `ps_gmp_min.h`). `long` aceita os dois;
  `int` recusa o bignum com uma mensagem que nomeia o `long`.
- `flo` é `double` (IEEE-754, 64 bits).
- Toda escrita numa variável declarada passa por `OP_COERCE_DECL`
  (`jinga_vm.c`, `PS_CASE(COERCE_DECL)`): é lá que o tipo é conferido hoje, e
  é lá que a faixa e o sinal entram. Nenhuma conversão implícita.
- A tabela única `vm/ps_tipos.def` define nome, pertinência (`aceita_*`),
  `decl/expr/count/model`. Tipo novo = uma linha; o código é a ordem (fim).

## Decisões

### 1. Exato: inteiro com sinal e mantissa de N bits

"Exato" quer dizer que a declaração **recusa** o valor que não cabe, em vez de
arredondar calado. Então:

- **`intN_t`** é inteiro **com sinal**, de N bits: faixa
  `[-2^(N-1), 2^(N-1)-1]`. `int8_t = 200` → erro; `int8_t = 127` → vale;
  `int8_t = -128` → vale. `int64_t = 2^63` → erro (o 63 já é o máximo).
  `int128_t`/`int256_t` medem o bignum (via `mpz`) e recusam o que passa.
- **`floN_t`** tem **N bits de mantissa** (ponto flutuante, não ponto fixo).
  A precisão cresce com o NOME, que é o que o pedido cobra — "o `flo8_t` não
  tem a precisão do `flo256_t`": `0.5` e `100.0` cabem em `flo8_t` (1 bit),
  `0.1` precisa de 52 bits (só `flo64_t` em diante), e o valor com mantissa
  maior que N é recusado com a frase "precisa de X bits de mantissa; N não
  bastam".
  - **Correção de desenho (medida no caminho):** a primeira versão tratava
    `floN_t` como **ponto fixo**; com F metade dos bits, `0.1` era recusado em
    TODAS as larguras, e a diferença de precisão do pedido desaparecia. Ponto
    flutuante de mantissa N é o único desenho em que o nome diz a precisão.

### 2. O valor na linguagem continua sendo `int`/`flo`

`type(x)` de um `int8_t` responde **`int`**; de um `flo8_t`, **`flo`**. O
tipo de largura é a **restrição da declaração** (como o `char`, que não é um
tipo de valor: nenhum valor responde `char` ao `type()`). Critério: nenhum
lote anterior criou um valor novo sem necessidade, e o `char` já provou que a
declaração restritiva resolve. Isso mantém o motor pequeno e o `long`/bignum
intactos.

### 3. Sinal: sempre com sinal, sem `uintN_t`

O pedido lista só `intN_t`/`floN_t` (com sinal). Byte/sem sinal não entrou e
não invento o que ele não pediu (regra do CLAUDE.md: sem recurso novo).

### 4. Aritmética **promove** para `int`/`long`, como em C

`int8_t a + int8_t b` dá um `int` (64 bits); a **restrição só morde na
escrita** (`int8_t c = a + b` estoura se passar de 127). Critério: é o que C
faz com promoção, e é o único jeito de `int8_t` não virar um tipo inteiro
paralelo com aritmética própria — o que exigiria reescrever `OP_ADD/SUB/MUL`.
`floN_t` opera como `flo` e a restrição morde na escrita.

### 5. `flo256_t` exato sem lib nova

O ponto fixo de N bits cabe em **i256 via `mpz`** (já no motor) e o `flo` de
até 64 bits; `flo128_t`/`flo256_t` usam o bignum como caixa do ponto fixo
(não precisam de MPFR — que não está instalado e é dependência nova).

## Implementação (ordem)

1. `vm/ps_tipos.def`: 12 linhas novas no FIM (ordem = código do bytecode).
   `aceita_intN`/`aceita_floN` = "é inteiro/flo **e** cabe/JÁ veio restrito".
   A faixa é conferida na declaração; a pertinência continua
   `V_INT`/`V_FLOAT`/bignum.
2. `OP_COERCE_DECL`: para `tipo >= TIPO_INT8`, conferir **faixa e sinal**
   (inteiro dentro de `[lo, hi]`, ponto fixo com denominador `2^F`), com
   erro nomeando o tipo e o valor. Fast-path: valor fora da faixa cai no
   teste lento.
3. `ps_tipos.h`: já resolve por nome; nada a fazer.
4. Checador (`tp_*`): o tipo do slot usa a mesma tabela; o caso literal
   (`int8_t x = 200`) dá erro na compilação, com a mesma frase.
5. Suíte: um caso por tipo (aceita o limite, recusa o limite+1, recusa o
   negativo/sinal), um de promoção, um de `floN_t` exato e um de "0.1 não
   cabe". No `casos_linguagem.c`.
6. Doc: seção 2.6 de `docs/linguagem/02-tipos-e-valores.md` + um exemplo em
   `examples/`.
7. Portões: `audita_exemplos_doc`, `--check` x motor (P2).
