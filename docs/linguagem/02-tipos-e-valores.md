# Referência da Linguagem — 2. Tipos e valores

A Jinga tem **tipagem estática**: tudo que tem tipo é conferido **antes
de rodar** — no `jinga --check` e no próprio `jinga`, que não executa um
programa com erro de tipo — como no Java. Declaração, reatribuição, parâmetro
e o padrão dele, retorno, campo de Entity, `self.campo`, `obj.campo`: uma
variável declarada com tipo (`int x = 5`) **é** daquele tipo, e a linguagem
**não converte** nada por conta própria. Uma variável criada sem tipo
(`x = 5`) tem o tipo **fixado na primeira atribuição**: `x = "a"` depois dela
é erro. Só `Null` não fixa nem conflita.

O que não dá pra saber antes de rodar — o valor de `json.parse`, de `d["k"]`,
de `l[0]` — é conferido **rodando**, no lugar tipado. Nada passa sem
conferência; só muda o momento. E o erro sai completo: o `--check` lista
**todos** os erros de tipo do arquivo, não só o primeiro.

---

## 2.1. Os tipos internos

| Tipo | `type()` devolve | Literal | Mutável? | Descrição |
|---|---|---|---|---|
| Inteiro | `"int"` | `42`, `0` | — (imutável) | 64 bits com **promoção automática a precisão arbitrária** (bignum) no estouro |
| Ponto flutuante | `"flo"` | `3.14` | — | IEEE-754 double |
| Booleano | `"bool"` | `True`/`False` | — | subtipo de inteiro (ver 2.4) |
| String | `"str"` | `"texto"` | não | sequência de caracteres Unicode (UTF-8) |
| Lista | `"list"` | `[1, 2]` | **sim** | sequência ordenada e homogênea/heterogênea |
| Tupla | `"tup"` | `(1, 2)` | não | sequência **imutável** |
| Dicionário | `"dict"` | `{ "k": v }` | **sim** | mapa chave→valor |
| Bytes | `"byte"` | `b"\x00\xff"`, `"x".encode()` | não | sequência de bytes crus (o tipo é `byte`; `bytes` é o módulo) |
| Nulo | `"Null"` | `Null` | — | ausência de valor |

Além destes, existem **valores-objeto**: instâncias de `Entity`, funções
(`funct`), módulos importados, `enum`, `model` — descritos nas suas
seções.

`json` é apenas outro **nome** para `dict` (o mesmo tipo).

#### A chave do literal de dict é uma expressão

No literal `{chave: valor}` a chave é **qualquer expressão**, como o índice de
`d[k] = v`: texto vai entre aspas, e um nome sem aspas é a **variável** com
aquele nome — não o texto. Nome que o arquivo não liga é `NameError` antes
de rodar, como em qualquer outra expressão.

```ps
k = "a"
funct f() { return "z" }
post({"tls": True})            # {'tls': True}    texto: com aspas
post({k: 1, k + "x": 2})       # {'a': 1, 'ax': 2} a variável k, e uma conta com ela
post({f(): 1, 1: "um"})        # {'z': 1, 1: 'um'} chamada e número
```

```ps
post({tls: True})              # NameError: name 'tls' is not defined
```

Bloco e dict se separam pela **posição** do `{`: em posição de instrução
(`if x {`, `Entity P {`) é bloco; em posição de expressão (`= {`, `f({`,
`return {`) é dict. Dentro de `Entity`, `model` e `class`, `nome: tipo` é
declaração de campo, não entrada de dict.

### `char` — um caractere

`char` serve em dois lugares: no operador `count`
(`count each char in frase`) e como **tipo de declaração**.

```ps
char a = "x"        # um caractere
char opa = 64       # inteiro converte pelo codepoint -> "@"
char c = "ç"        # acento conta como UM caractere
char e = 134071     # "𠮷" (U+20BB7: fora do plano básico, 4 bytes em UTF-8)
```

O que ele garante é **um caractere só** — declarar com mais de um é erro, e
`1.5` também:

```ps
char c = "abc"      # AttributedValueError: variável c esperava char (um caractere), recebeu 3
char c = 1.5        # AttributedValueError: variável c esperava char
char c = -1         # ConversionError: -1 nao e um caractere valido
```

`char` é a restrição da **declaração**, não um tipo separado em runtime: o
valor guardado é uma `str` de comprimento 1, e `type()` responde `"str"`. Não
existe construtor `char()` — pra converter um número use `chr(n)`. O inteiro
como codepoint vale **só na declaração**: em parâmetro (`funct f(char c)`),
retorno (`char funct`) e campo, `char` é um caractere de texto, e um inteiro
ali é erro de tipo.

`char funct` existe, como qualquer outro tipo: o que vem antes do `funct` é o
tipo de retorno, e não há lista branca — ver a seção 6.4.

O tipo de retorno é um contrato conferido antes de rodar: todo `return` e
toda saída da funct têm que ser daquele tipo (seção 6.4). `int` e `bool` têm,
além disso, o sentinela 500/False da seção 6.

---

## 2.2. Descobrindo o tipo — `type(x)`

O builtin `type(x)` devolve o **nome** do tipo como string. É a única forma: o
método `.type()`, que todo valor tinha, saiu no 18.0.0.

```ps
post(type(42))        # int
post(type(3.14))      # flo
post(type("oi"))      # str
post(type([1,2]))     # list
post(type((1,2)))     # tup
```

Um número gigante (bignum) continua sendo `"int"` — a promoção é transparente:

```ps
g = 99999999999999999999999999999999999999
post(type(g))         # int
```

### `long` — o inteiro que não promete 64 bits

A promoção é transparente no VALOR, mas não na **declaração**: `int` promete
que cabe em 64 bits, e por isso recusa um bignum.

```ps
x = 1103515245 * 99999999999999999    # estourou: virou bignum
int y = x
# AttributedValueError: variável y esperava int, e o valor nao cabe em 64 bits
#                       (declare como 'long y' pra aceitar inteiro de qualquer tamanho)
long z = x                            # aceita (outro nome: `y` já é int)
```

`long` é a declaração sem essa promessa — inteiro de qualquer tamanho, como em
C. Aceita os dois lados: `long b = 42` também vale (alarga, não converte).

A mesma frase vale pro parâmetro (`parâmetro n de f() esperava int, e o valor
nao cabe em 64 bits`), pro retorno de `int funct` e pro campo `int` de classe:
o `type()` do valor responde `int`, e "esperava int, recebeu int" se
contradiria.

É **chamável** como os outros tipos, e converte igual ao `int`:

```ps
x = 1103515245 * 99999999999999999
post(long("123"), long(3.9), long())     # 123 3 0
post(x is long, 5 is long, "a" is long)  # True True False
```

`type()` de um `long` responde `"int"`, porque o **valor** é um inteiro — a
declaração é uma restrição de quem escreve, não um tipo separado em runtime. É
a mesma ideia do [`char`](#25-char--a-declaração-de-um-caractere), que guarda
uma `str`.

---

## 2.3. Veracidade (*truthiness*)

Em contexto booleano (`if`, `while`, `and`, `or`, `not`), o valor é convertido
segundo estas regras:

| Valor | Verdadeiro quando |
|---|---|
| `int`/`flo` | diferente de zero |
| `bool` | `True` |
| `str`/`byte` | não vazio (`len > 0`) |
| `list`/`tup` | não vazia |
| `dict` | tem ao menos uma entrada |
| `Null` | **sempre falso** |
| Entity/instância/função | **sempre verdadeiro** |

```ps
if ([]) { post("não entra") }      # lista vazia é falsa
if ("x") { post("entra") }         # string não vazia é verdadeira
if (Null) { post("não entra") }    # Null é falso
```

---

## 2.4. Booleano é um inteiro

`bool` é subtipo de `int`: `True` vale `1` e `False` vale `0` em qualquer
operação aritmética ou de comparação.

```ps
post(True + True)     # 2
post(False < 3)       # True
post([10, 20][True])  # 20  (índice 1)
```

---

## 2.5. `Null` — ausência de valor

`Null` representa "sem valor". Regras:

- **Não se ordena.** Qualquer `<`, `>`, `<=`, `>=` com `Null` de um dos lados
  **levanta** `TypeError: '<' not supported between instances of 'Null' and
  'int'` — inclusive `Null >= Null`. Antes devolvia `False`, e a justificativa
  era "melhor que erro"; na prática `if x > 0` com `x` nulo caía no `else`
  **sem avisar**, enquanto `"abc" < 5` levantava. Eram duas políticas para o
  mesmo erro. Quem quer o teste sem levantar escreve `x != Null` antes.
- Em igualdade, `Null == Null` é `True`; com **qualquer** outra coisa é
  `False`, inclusive `Null == 0`, `Null == False` e `Null == ""`.
- **Escreve e imprime como `Null`**, com inicial maiúscula, igual a `True` e
  `False`. É a única grafia: `null`, `None` e `none` não são literais (seção
  1.6.4). Em **JSON** o nulo é `null` minúsculo, porque ali vale a
  especificação do formato, não a da linguagem: `json.stringify({"a": Null})`
  dá `{"a": null}`.

---

## 2.6. Declaração com tipo — checada, nunca convertida

Declarar o tipo antes do nome torna a atribuição **checada**:

```ps
int   idade = 30
str   nome  = "ana"
flo   preco = 9.90
bool  ativo = True
```

A checagem vale em **toda** escrita na variável, não só na declaração: `s = 42`
depois de `str s = "oi"` é erro (`variável s esperava str`), e `n = "7"` depois
de `int n = 1` **também** — `"7"` é `str`, não `int` — ver seção 4.6.4.

**Não existe conversão implícita.** O valor tem que **já ser** do tipo
declarado. Quem quer converter escreve a conversão: `int("7")`, `flo(5)`,
`str(42)`. Se você tem terra, não vira cacau em pó sozinho.

| Alvo | Aceita | Recusa |
|---|---|---|
| `int` | `int` | `flo` (mesmo `5.0`), `str` (mesmo `"7"`), `bool` |
| `flo` | `flo` | `int` (mesmo `5`), `str` (mesmo `"1.5"`), `bool` |
| `str` | `str` | `int`, `flo`, `bool` (não "stringifica") |
| `bool` | `bool` | `int` (mesmo `1`), etc. |
| `long` | inteiro de qualquer tamanho (`int` **é** inteiro — não há conversão aí) | o resto |
| `list` `dict` `tup` | o próprio tipo | os demais |
| `byte` | bytes (`b"..."`, `.encode()`, arquivo em `"rb"`) | `str` (mesmo `"abc"`) e o resto |
| `Object` | qualquer valor: texto, número, `bool`, coleção, `byte`, instância de classe, servidor, conexão, arquivo, **funct** (lambda, nomeada, builtin, método) e tipo (desde o 17.0.17; antes recusava texto, coleção e escalar) | `Null` |


Tipo errado é **`AttributedValueError`**, sempre — não há mais "quase
converteu":

```ps
int  x = "7"      # AttributedValueError — "7" é str; escreva int("7")
flo  f = 5        # AttributedValueError — 5 é int; escreva flo(5)
int  y = 5.0      # AttributedValueError — não trunca
str  s = 42       # AttributedValueError — não "stringifica"; escreva str(42)
int  z = "abc"    # AttributedValueError — o mesmo caso do "7"
```

Já foi diferente: `int x = "7"` virava `7` e `flo f = 5` virava `5.0`
("conversões que não perdem informação"). Saiu porque conversão que ninguém
escreveu é conversão que ninguém vê — e a regra da linguagem é uma só:
converter é `tipo(valor)`, explícito.

### 2.6.0. O tipo opcional `T?` — aceita `T` ou `Null`

O `?` colado depois de um tipo marca que o valor também pode ser `Null`:
`str?` é o tipo `str|Null`. Serve em variável, campo de `Entity`, parâmetro e
retorno:

```ps
str?  apelido = Null      # Null ou texto
apelido = "ana"           # ok; apelido = 42  ->  AttributedValueError

Entity Usuario {
    nome: str
    apelido: str? = Null
}

str? funct busca() { return Null }
```

Sem o `?`, o tipo continua **sem `Null`** (`str x = Null` é
`AttributedValueError`, como antes). O `?` é só a forma de escrever; o
motor já comparava tipo união (`a|b`) por dentro. Escrever `str|int` à mão na
declaração continua recusado — o `?` é a forma de dizer "T ou Null".

### 2.6.1. Tipos de largura fixa (8 a 256 bits)

Doze tipos com a **largura no nome**, e o valor continua sendo `int`/`flo` — a
largura é a **restrição da declaração**, como o `char`. Toda escrita
(declaração, atribuição, parâmetro) é conferida; o valor que não cabe é
recusado, nunca arredondado:

- **inteiros com sinal**: `int8_t`, `int16_t`, `int32_t`, `int64_t`,
  `int128_t`, `int256_t` — faixa `[-2^(N-1), 2^(N-1)-1]`;
- **ponto flutuante com N bits de mantissa**: `flo8_t`, `flo16_t`, `flo32_t`,
  `flo64_t`, `flo128_t`, `flo256_t` — a **precisão cresce com o nome**.

```ps
int8_t  a = 127          # vale (o máximo)
int8_t  b = -128         # vale (o mínimo)
int8_t  c = 200          # AttributedValueError: estoura a faixa de 8 bits
int8_t  d = a + 1        # a soma promove para int; a escrita estoura
int256_t g = 2 ** 200    # vale: mede o bignum
flo8_t  h = 0.5          # vale (1 bit de mantissa)
flo8_t  i = 0.1          # erro: precisa de 52 bits de mantissa; 8 não bastam
flo64_t j = 0.1          # vale
```

`type(a)` responde `int` (de um `floN_t`, `flo`); `a is int8_t` faz a mesma
conta da declaração — `5 is int8_t` é `True`, `200 is int8_t` é `False`. A
aritmética **promove** para `int`/`long`/`flo`, como em C: a restrição morde
na escrita. Uma declaração mais larga aceita a mais estreita (`int8_t` ->
`int32_t`).

---

## 2.7. Conversão explícita

Há dois mecanismos, do mais direto ao mais tolerante:

1. **Construtores builtin** — `int(x)`, `flo(x)`, `str(x)`, `bool(x)`,
   `list(x)`. Convertem ou estouram se impossível:

   ```ps
   n = int("42")        # 42
   s = str(3.14)        # "3.14"
   l = list("abc")      # ["a", "b", "c"]
   ```

2. **Lib `Parsing` com alvo `to <tipo>`** — conversão *tolerante* (não estoura;
   devolve o que der), boa para entrada suja. O `to <tipo>` diz o tipo-alvo às
   funções do `Parsing`; **não é um cast solto** — `"7" to int` sozinho não
   converte (continua string). Detalhada na seção de bibliotecas.

   ```ps
   import Parsing

   int n = Parsing.integer("  127.abc ", to int)
   ```

---

## 2.8. Torre numérica e promoção

Em operação mista, a linguagem promove assim:

- `int OP int` → `int` (com promoção a **bignum** se estourar 64 bits).
- Qualquer operando `flo` → o resultado é `flo`.
- `bool` participa como `int` (0/1).

```ps
post(2 + 3)          # 5      (int)
post(2 + 3.0)        # 5.0    (flo)
post(9223372036854775807 + 1)   # 9223372036854775808  (bignum, sem estourar)
```

A divisão `/` é **sempre real** (resultado `flo`), inclusive entre inteiros:
`7 / 2` é `3.5`. O `%` segue o **sinal do divisor**: `-1 % 3` é `2`.

---

## 2.9. Mutabilidade

- **Mutáveis:** `list`, `dict` — podem ser alteradas no lugar (`addEnd`,
  `l[0] = x`, `d["k"] = v`).
- **Imutáveis:** `str`, `tup`, `byte`, números — operações geram um novo valor.

```ps
l = [1, 2]
addEnd(l, 3)         # l vira [1, 2, 3] (mesma lista)

t = (1, 2)
# t[0] = 9         # erro — tupla é imutável
```
