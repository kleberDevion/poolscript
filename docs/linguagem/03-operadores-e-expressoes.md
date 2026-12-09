# Referência da Linguagem — 3. Operadores e expressões

Uma **expressão** é qualquer trecho que o motor avalia até um valor: um literal,
um nome, uma chamada, ou combinações disso por **operadores**. Esta seção
especifica todos os operadores da linguagem — o que cada um faz, sobre que
tipos, o que devolve, quando dá erro — e as regras que governam como uma
expressão maior é montada a partir das menores: **precedência**,
**associatividade** e **curto-circuito**. As regras de cada nível, como o
parser lê, estão em [A gramática](gramatica.md#as-expressões).

Cada
comportamento desta seção foi verificado rodando o mesmo fonte nos dois e
comparando a saída.

---

## 3.1. Precedência e associatividade

A tabela abaixo vai do **mais fraco** (liga por último, no topo da árvore) ao
**mais forte** (liga primeiro). Operadores na mesma linha têm a mesma
precedência e são resolvidos pela associatividade indicada.

| # | Categoria | Operadores | Assoc. |
|--:|---|---|---|
| 1 | Condicional (ternário) | `A if C else B` | à direita |
| 2 | OU lógico | `or` &nbsp; `\|\|` | à esquerda |
| 3 | E lógico | `and` &nbsp; `&&` | à esquerda |
| 4 | Negação lógica | `not` &nbsp; `Not` &nbsp; `!` | prefixa (à direita) |
| 5 | Comparação, pertinência, tipo, contagem | `==` `!=` `<` `>` `<=` `>=` &nbsp; `is` `is not` &nbsp; `in` `not in` &nbsp; `count` | à esquerda |
| 6 | OU bit a bit | `\|` | à esquerda |
| 7 | XOR bit a bit | `^` | à esquerda |
| 8 | E bit a bit | `&` | à esquerda |
| 9 | Deslocamento | `<<` &nbsp; `>>` | à esquerda |
| 10 | Adição / subtração | `+` &nbsp; `-` | à esquerda |
| 11 | Multiplicação / divisão / módulo | `*` &nbsp; `/` &nbsp; `%` &nbsp; `//` | à esquerda |
| 12 | Unários | `+` &nbsp; `-` &nbsp; `~` &nbsp; `await` | prefixa (à direita) |
| 13 | Potência | `**` | **à direita** |
| 14 | Pós-fixados | chamada `()` &nbsp; membro `.x` &nbsp; índice/fatia `[…]` &nbsp; `++` `--` | à esquerda |
| 15 | Primários | literais, nomes, `(…)`, `[…]`, `{…}` | — |

Exemplos verificados:

```ps
post(2 + 3 * 4)      # 14   — `*` (11) antes de `+` (10)
post(1 | 2 & 3)      # 3    — `&` (8) antes de `|` (6): 1 | (2 & 3)
post(1 + 2 << 3)     # 24   — `+` (10) antes de `<<` (9): (1 + 2) << 3
post(not 1 == 1)     # False — `==` (5) antes de `not` (4): not (1 == 1)
```

> **`not`/`!` é mais fraco que a comparação** (nível 4 < nível 5):
> `not a == b` é `not (a == b)`, nunca `(not a) == b`. Para negar só o
> operando, use parênteses: `(not a) == b`.

Use **parênteses** `(…)` sempre que quiser forçar uma ordem diferente da tabela
— eles são o nível primário (15) e vencem tudo.

---

## 3.2. Operadores aritméticos

Operam sobre `int`, `flo` e `bool` (bool conta como `0`/`1`). O resultado segue
a **torre numérica** (ver seção 2): se qualquer operando é `flo`, o resultado é
`flo`; caso contrário é `int` (com promoção automática a bignum se estourar 64
bits).

| Op | Nome | Sobre |
|---|---|---|
| `+` | soma / concatenação | números; **também** `str`+`str`, `list`+`list`, `tup`+`tup` |
| `-` | subtração | números |
| `*` | multiplicação / repetição | números; **também** sequência*`int` (`list`, `tup`, `str`) |
| `/` | divisão | números — **sempre** verdadeira (resultado `flo`) |
| `//` | divisão inteira | números — quociente com **piso** (resultado `int` entre inteiros) |
| `%` | módulo (resto) | números |
| `**` | potência | números — associa à **direita** |

### 3.2.1. Divisão é sempre real

`/` **nunca** trunca: o resultado é `flo`, mesmo quando divide exato.

```ps
post(7 / 2)     # 3.5
post(10 / 5)    # 2.0   — não é 2 (int); é flo
```

Para o quociente **inteiro** existe `//` — ver 3.2.3.

### 3.2.2. Módulo segue o sinal do divisor

`%` usa a semântica de **piso**: o resto tem o **sinal do divisor**, não o do
dividendo.

```ps
post(-7 % 3)    # 2    (não -1)
post(7 % -3)    # -2
```

### 3.2.3. `//` — divisão inteira

`//` devolve o quociente com **piso** — arredonda para baixo, não trunca para
zero. Entre inteiros o resultado é `int`; com qualquer `flo` envolvido é `flo`.

```ps
post(7 // 2)      # 3
post(-7 // 2)     # -4    piso, não -3
post(7 // -2)     # -4
post(7.0 // 2)    # 3.0
```

**Por que ele existe.** `/` é sempre real, então o único jeito de tirar
quociente inteiro era `int(a / b)` — que passa por `double` e perde precisão
exatamente onde a linguagem não deveria perder, já que o `int` dela é de
precisão arbitrária:

```ps
post(int(10000000000000001 / 1))   # 10000000000000000   ← perdeu 1
post(10000000000000001 // 1)       # 10000000000000001   ← exato
```

`//` por zero levanta `ZeroDivisionError: integer division or modulo by zero`.

> **`//` não é mais comentário.** Era comentário de linha até esta mudança. O
> comentário de linha é `#`, que a linguagem sempre aceitou. Não dava pra ter
> os dois: `x = a // b` teria que ser divisão num contexto e comentário no
> outro, e nenhuma regra de desambiguação sobrevive a `a //b` contra `a  // b`.

### 3.2.3b. `**` — potência

```ps
post(2 ** 10)        # 1024
post(2 ** 0)         # 1
post(2 ** -1)        # 0.5     expoente negativo cai pra flo
post(2 ** 100)       # 1267650600228229401496703205376   (bignum)
post(1.5 ** 2)       # 2.25
```

A precedência dele tem três regras:

```ps
post(-2 ** 2)        # -4      liga mais FORTE que o unário à esquerda
post(2 ** -1)        # 0.5     e mais FRACO à direita
post(2 ** 3 ** 2)    # 512     associa à DIREITA: 2 ** (3 ** 2)
```

`0 ** -1` levanta `ZeroDivisionError: 0.0 cannot be raised to a negative power`.

O builtin **`pow(base, expo)`** faz o mesmo, e tem um terceiro argumento que o
operador não tem: `pow(base, expo, mod)` calcula `(base ** expo) % mod` **sem
materializar a potência inteira** — o único jeito viável com expoente grande.

```ps
post(pow(2, 10))          # 1024
post(pow(3, 200, 1000))   # 1
```

### 3.2.4. Repetição de sequência

`*` entre uma **sequência** e um **int** repete a sequência — vale para `list`,
`tup` e `str`:

```ps
post([0] * 3)        # [0, 0, 0]
post("ab" * 3)       # ababab
post("-" * 40)       # uma régua de 40 traços
```

Multiplicar sequência por algo que não é `int` é erro, e a mensagem nomeia o
lado errado:

```ps
post("ab" * 1.5)     # TypeError: can't multiply sequence by non-int of type 'flo'
```

> Esta seção dizia que `str * int` **não** funciona e mandava usar a lib de
> string. Funciona desde que a repetição de string entrou no motor — o exemplo
> ensinava exatamente o contrário do que a linguagem faz.

### 3.2.5. `+` concatena, mas NÃO faz coerção

`+` soma números **ou** concatena duas sequências do mesmo tipo. O que ele
**não** faz é misturar tipos: `str` + número é **erro**, nos dois sentidos.
Para montar texto com números, converta com `str()` (ou use uma f-string).

```ps
post("a" + "b")          # "ab"
post([1] + [2])          # [1, 2]
post((1, 2) + (3, 4))    # (1, 2, 3, 4)
post("a" + 1)            # TypeError: can only concatenate str (not "int") to str
post(1 + "a")            # TypeError: unsupported operand type(s) for +: 'int' and 'str'
post("n = " + str(5))    # "n = 5"   
post(f"n = {5}")         # "n = 5"    (idiomático)
```

O texto muda conforme quem está à **esquerda**: com sequência à esquerda o erro
diz qual dos dois lados é o estranho (`not "int"`); nos outros casos ele lista
os dois.

`-`, `/`, `%` com qualquer `str` envolvida também são erro
(`unsupported operand type(s) for -: 'str' and 'int'`). `*` é a exceção: com
`int` do outro lado ele **repete** — ver 3.2.4.

### 3.2.6. Divisão / módulo por zero

Dividir ou tirar módulo por zero levanta erro em tempo de execução,
capturável com `try`/`catch` (os nomes dos tipos de erro estão na seção de
exceptions):

```ps
try {
    x = 1 / 0
} catch (e) {
    post("erro:", e)     # erro: division by zero (linha 2)
}
```

---

## 3.3. Operadores de comparação

Devolvem sempre `bool`.

| Op | Significado |
|---|---|
| `==` | igual |
| `!=` | diferente |
| `<` `>` `<=` `>=` | ordem (magnitude) |

### 3.3.0. `=` não compara

`=` é atribuição; comparar é `==`. Num lugar em que só cabe expressão (a
condição do `if`/`while`, dentro de parênteses, de um item, de um `return`), o
`=` depois de um valor é erro, no próprio `=`, dizendo o que usar:

```ps
if x = 5 {        # SyntaxError: '=' e atribuicao; pra comparar use '=='
if x += 5 {       # SyntaxError: '+=' e atribuicao; pra comparar use '=='
```

Os operadores escritos ao contrário (`=>`, `=<`, `=!`) não existem, e o erro
diz qual vale: `'=>' nao existe: use '>='` (o mesmo pra `<=` e `!=`).

### 3.3.1. `===` e `!==` NÃO existem

Foram removidos em 29/08. Escrever qualquer um dos dois é erro de sintaxe, com
a mensagem dizendo o que usar no lugar:

```texto
SyntaxError: `===` nao existe nesta linguagem; use `==`
```

**Por que saíram:** eles nunca foram igualdade estrita. Compilavam para o
**mesmo opcode** do `==`, então `False === Null` respondia igualzinho a
`False == Null`. Quem escrevia `x === Null` acreditando estar protegido da
comparação frouxa estava rodando exatamente a comparação frouxa — o operador
tinha nome de uma coisa e comportamento de outra, e isso custou tempo de
depuração real.

Se você quer comparar **valor e tipo**, compare o tipo junto:

```ps
x = 0
if x == 0 and type(x) == "int" {
    # só entra com int 0, não com 0.0 nem False
}
```

### 3.3.2. Igualdade compara VALOR, entre tipos numéricos e por estrutura

- Números de tipos diferentes se comparam pelo valor, **exato**: `1 == 1.0`
  é `True`, e `9007199254740993 == 9007199254740992.0` é `False` (o `flo`
  não guarda o último dígito, e a comparação não arredonda o `int`). A ordem
  (`<`, `>`...) também é exata, e a chave de dict acha o número que o `==`
  diz igual (`d[2 ** 64]` acha a chave `2.0 ** 64`).
- `nan` não é igual nem se ordena com nada (nem com ele mesmo): todas as
  comparações dão `False`, e o `!=` dá `True`.
- `bool` é subtipo de `int`: `1 == True` e `0 == False` são `True`
  (`2 == True` é `False`).
- Listas, tuplas e **dicts** comparam por **conteúdo** (igualdade estrutural),
  não por identidade. Em dict a ordem das chaves não importa. Qualquer
  profundidade compara (a descida não usa a pilha do C), e a estrutura que
  contém a si mesma compara pela forma: o par que já está sendo comparado
  conta como igual, então duas listas `[1, <ela mesma>]` são iguais.

```ps
post(1 == 1.0)                          # True
post(1 == True)                         # True
post([1, 2] == [1, 2])                  # True
post({"a": 1, "b": 2} == {"b": 2, "a": 1})   # True
post({"a": 1} == {"a": 2})              # False
```

Tipos diferentes que não sejam numéricos nunca são iguais: `5 == "5"` é
`False`, e `[1, 2] == (1, 2)` também. Por isso lista e tupla também não se
**ordenam** entre si: `[1] < (2,)` é `TypeError: '<' not supported between
instances of 'list' and 'tup'`.

### 3.3.3. `Null` na comparação

`Null` só é igual a `Null`. Na **igualdade** ele não equivale a zero, a `False`
nem a string vazia — `Null == 0` é `False`. Nas comparações de **ordem** (`<`,
`>`, `<=`, `>=`), qualquer lado `Null` **levanta** `TypeError`: `Null` não tem
magnitude, e devolver `False` escondia o erro.

```ps
post(Null == Null)   # True
post(Null == 0)      # False
post(Null < 5)       # TypeError: '<' not supported between instances of 'Null' and 'int'
post(Null >= 0)      # TypeError: '>=' not supported between instances of 'Null' and 'int'
```

Para testar sem levantar, compare com `Null` antes:

```ps
x = Null
if x != Null and x > 0 {
    post("positivo")
}
```

> Esta seção dizia que `Null == 0` é `True` e que ordem com `Null` devolve
> `False`. As duas coisas mudaram: comparar `Null` com `<` era o pior caso —
> `if x > 0` com `x` nulo caía no `else` **sem avisar**, enquanto `"abc" < 5`
> levantava. Duas políticas para o mesmo erro.

### 3.3.4. Comparações são associativas à ESQUERDA (não encadeiam)

`a < b < c` **não** é o encadeamento matemático `(a < b) and (b < c)`; é a
avaliação normal à esquerda `(a < b) < c` — e como `a < b` é um `bool` (0/1), o
segundo `<` compara esse bool com `c`. Quem quer o encadeamento escreve os dois
lados: `a < b and b < c`.

```ps
post(1 < 2 < 3)   # True   → (1<2)=True, True<3 → 1<3 → True  (coincidência)
post(3 > 2 > 1)   # False  → (3>2)=True, True>1 → 1>1 → False
```

Para a intenção de "está no intervalo", escreva explicitamente:
`a < b and b < c`.

---

## 3.4. Operadores lógicos

Duas grafias equivalentes: `and`/`&&`, `or`/`||`, `not`/`!` (e `Not`).
Precedência: `not` (4) é mais forte que `and` (3), que é mais forte que
`or` (2).

### 3.4.1. Curto-circuito

`and` e `or` avaliam o operando da direita **só quando necessário**:

- `A and B` — se `A` é falso, `B` **não** é avaliado.
- `A or B` — se `A` é verdadeiro, `B` **não** é avaliado.

Isso vale para efeitos colaterais: no exemplo, `f()` só roda no último caso.

```ps
funct f() {
    post("  f() rodou")
    return True
}

r1 = True or f()      # f() NÃO roda
r2 = False and f()    # f() NÃO roda
r3 = False or f()     # f() roda
```

### 3.4.2. Resultado é sempre `bool`

Os operadores lógicos **não devolvem o operando** — devolvem sempre um `bool`,
resultado da avaliação de verdade dos operandos (ver *truthiness* na seção 2).
`0 or "x"` é `True`, não `"x"`.

```ps
post(0 or "x")       # True    (não "x")
post("a" and "b")    # True    (não "b")
post(1 and 0)        # False
post(not 0)          # True
```

> Consequência prática: `nome = entrada or "anônimo"` **não** dá o valor
> padrão — `or` devolve `True`, não o texto. Use um ternário:
> `nome = entrada if entrada else "anônimo"`.

---

## 3.5. Identidade de tipo — `is`, `is not`

`is` **não** compara identidade de objeto. É o **operador de verificação de
tipo**: `valor is Tipo` pergunta se `valor` é daquele tipo, e
`Tipo is Tipo` compara dois tipos. O lado direito costuma ser um nome de tipo
(`int`, `str`, `flo`, `bool`, `list`, `dict`, `tup`, `json`).

```ps
post(5 is int)        # True
post("x" is str)      # True
post(5 is str)        # False
post(3.0 is flo)      # True
x = [1, 2]
post(x is list)       # True
post(x is not dict)   # True
```

`json` e `dict` são o mesmo tipo, então `d is json` e `d is dict` coincidem
(ver seção 2). Para obter o nome do tipo como texto, use `type(x)`.

À direita vale **todo nome de tipo que a declaração aceita**, e a resposta é a
da declaração: `v is T` é `True` exatamente quando `T x = v` aceitaria o
valor. Por isso:

- `x is Object` segue a regra do `Object` (qualquer valor, menos `Null`; um
  tipo também: `int is Object` é `True`, como `int is type`), e
  o nome tem que ser o canônico: `x is str` (não existe `x is String`);
- com uma classe, a instância responde pela classe dela **e pelas ancestrais**
  (`Animal a = Cao()` vale, então `Cao() is Animal` é `True`);
- com um enum, responde se o valor é o de um dos membros (`Cor.RED is Cor`);
- **classe com classe** (e model com model, enum com enum) é identidade, como
  `int is str`: `Cao is Cao` é `True`, `Cao is Animal` é `False`.

```ps
class Animal {
}
class Cao(Animal) {
}
Cao c = Cao()
post(c is Cao, c is Animal, Animal() is Cao)   # True True False
post(Cao is Animal)                            # False
```

**`x is Null`** vale, e é o idioma pro teste de ausência. `type(Null)` é
literalmente `"Null"`, então ali o nome ocupa a posição de tipo com sentido.

### `is` com literal à direita é erro

Um literal **escalar** do lado direito é `SyntaxError`:

```ps
x is 5        # SyntaxError: 'is' com literal 'int' a direita — 'is' compara TIPO (`x is int`); para comparar valor use '=='
x is "abc"    # idem, 'str'
x is 5 is int # o literal continua sendo o da direita do primeiro `is`
```

A recusa vale para `int`, `flo`, `str` e `bool`. Literal de **lista, tupla e
dicionário** à direita passa, e devolve `False` — nenhum valor tem esses
literais por tipo:

```ps
x = 5
post(x is (1, 2), x is {"a": 1}, x is [1])   # False False False
```

**Por quê.** Antes, lado direito que não era tipo caía em **igualdade de valor
sem avisar**: `x is 0` digitado no lugar de `x == 0` virava comparação, dava o
resultado "certo" e nunca reclamava — até o dia em que não desse. Aqui é erro,
e não aviso, porque a linguagem não tem canal de aviso e foi justamente o
silêncio que criou o problema.

O erro é de **compilação**, então o `jinga --check` do editor já o mostra.
`x is y` com dois nomes continua valendo: `y` pode guardar um tipo.

---

## 3.6. Pertinência — `in`, `not in`

`x in c` testa se `x` está no contêiner `c`; devolve `bool`.

- **lista / tupla:** se algum elemento é igual a `x` (usa a igualdade de 3.3).
- **string:** se `x` (um `str`) é **substring** de `c`.
- **dict / json:** se `x` é uma **chave**.

```ps
post(2 in [1, 2, 3])        # True
post("ab" in "xabz")        # True    (substring)
post("k" in {"k": 1})       # True    (chave)
post(5 in {"5": 1})         # False   (a chave é o texto "5", não o int 5)
post(9 not in [1, 2, 3])    # True
```

A chave **não** é comparada por tipo exato: número e bool se encontram entre si,
pela mesma igualdade de 3.3 (`1 == 1.0 == True`). Texto é que nunca casa com
número:

```ps
d = {1: "a"}
post(1 in d, 1.0 in d, True in d, "1" in d)   # True True True False
```

---

## 3.7. Operadores bit a bit

`&` (E), `|` (OU), `^` (XOR), `<<` / `>>` (deslocamento) e o unário `~` (NÃO
bit a bit) operam entre `int`; `flo` e `str` são erro. Deslocamento por valor
negativo é erro.

```ps
post(5 & 3)     # 1
post(5 | 2)     # 7
post(5 ^ 1)     # 4
post(1 << 4)    # 16
post(~5)        # -6      (~x == -x-1)
```

**`bool` entra nos binários como 0/1**, igual ao resto da aritmética
(`True + 1` é 2). O unário `~` é a exceção, e recusa:

```ps
post(True & 1, True | False, True ^ 1, True << 1)   # 1 1 0 2
post(~True)     # TypeError: bad operand type for unary ~: 'bool'
```

Precedência entre eles (do mais forte pro mais fraco): `<<`/`>>` (9), `&` (8),
`^` (7), `|` (6) — todos **mais fortes** que a comparação e **mais fracos** que
`+`/`-`.

---

## 3.8. Operadores unários

Prefixos, nível 12:

| Op | Efeito |
|---|---|
| `-` | negação numérica (`-x`) |
| `+` | identidade numérica (`+x`, devolve o número; `bool` vira `int`, como na conta) |
| `~` | complemento bit a bit (`int`) |
| `not` / `!` | negação lógica (nível 4, ver 3.4) |
| `await` | aguarda uma corotina (ver seção de assíncrono) |

```ps
post(-5)    # -5
post(+5)    # 5
post(~0)    # -1
```

`-`, `+` e `~` em algo que não é número (`~` só em `int`) são
`TypeError: bad operand type for unary -: 'str'`, com o operador escrito. O
`+` em texto passava calado até o 17.0.17 (não fazia nada).

### 3.8.1. A recusa antes de rodar

Quando os tipos dos dois lados são certos pelo que está escrito (literal,
variável declarada, retorno conhecido), a conta que a VM recusaria é acusada
pelo `--check` — e rodar mostra o mesmo erro, sem rodar nada —, com a mesma
frase que sairia rodando: `str s = "a" + 1` →
`TypeError: can only concatenate str (not "int") to str`; `"%d" % 5` →
`unsupported operand type(s) for %: 'str' and 'int'` (o `%` não formata
texto); `[1] < (1,)`, `-"a"`, `~1.5`. Vale também na atribuição com operador
(`x += "a"` num `int x`). Com tipo que só se sabe rodando, o erro sai rodando,
como antes.

---

## 3.9. Expressão condicional (ternário)

Forma `then if cond else else` — o valor à esquerda do `if` quando a condição é
verdadeira, senão o da direita do `else`. Associa à direita, então dá pra
encadear:

```ps
n = 42
sinal = "positivo" if n > 0 else "não-positivo"

faixa = "alto" if n > 100 else "médio" if n > 10 else "baixo"
# lê-se: "alto" if n>100 else ("médio" if n>10 else "baixo")
```

O ramo não escolhido **não** é avaliado (curto-circuito, como o `and`/`or`).

O `else` é obrigatório: `x if cond` sozinho é `SyntaxError: faltou 'else' no
ternario: valor if condicao else outro`, apontado no `if`.

---

## 3.10. Contagem — `count`

`count` conta ocorrências dentro de um contêiner. Tem duas formas, com
significados diferentes:

- **Infixa — conta um VALOR:** `Tipo(valor) count in contêiner` devolve quantas
  vezes aquele valor aparece.
- **Sufixa — conta por TIPO:** `Tipo in contêiner count` devolve quantos
  elementos são daquele tipo.

```ps
post(int(2) count in [2, 2, 3, 2])   # 3   (quantas vezes o valor 2 aparece)
post(int in [2, 2, 3, 2] count)      # 4   (quantos elementos são int)
```

`char` conta os elementos que são **um caractere**, qualquer um — o espaço e o
TAB inclusive, a mesma regra da declaração `char sp = " "`. Numa `str`, cada
caractere é um elemento:

```ps
post(char in "a b\tc" count)                  # 5
post(char in ["a", " ", "ab", "ç"] count)        # 3   ("ab" tem dois)
post(int(97) count in b"aab", int in b"aab" count)   # 2 3
```

Num `byte`, cada elemento é o **int** do byte, como no `for each`. Todo tipo
vale como lado esquerdo — `byte`, `long`, `Object` e `PoolFile` também:
`byte in [1, b"x", "s"] count` é 1, e `long in [1, 2 ** 70] count` é 2 (o
`long` aceita os dois, como na declaração).

O valor entre parênteses é **um só**, sem nome e sem `*` ou `**`, em toda forma
do `count` (também na `count int(7) in l` e no `count each int(7) in l`). O
resto é `SyntaxError` antes de rodar, no trecho que causa:

```ps
list xs = [7, 7, 1]
list l = [7]
post(int(*l) count in xs)   # SyntaxError: 'count' nao aceita '*' no valor: o valor entre parenteses e um so
```

```erro
SyntaxError: 'count' nao aceita '*' no valor: o valor entre parenteses e um so
```

Com nome (`int(v=7)`), a frase é `'count' nao aceita argumentos nomeados no
valor`; com dois valores (`int(7, 8)`), `'count' aceita no maximo um valor
entre parenteses`.

---

## 3.11. Operadores pós-fixados

Ligam mais forte que qualquer operador binário (nível 14, o topo da tabela de
3.1 — o 13 é a potência) e encadeiam à
esquerda. São detalhados em suas próprias seções; aqui fica só o resumo de
precedência:

| Forma | Significado | Seção |
|---|---|---|
| `f(args)` | chamada de função/método | Funções |
| `obj.membro` | acesso a membro / método / chave de dict | Entity, Dict |
| `seq[i]` | indexação | Tipos / Coleções |
| `seq[a:b:c]` | fatiamento | Tipos / Coleções |
| `x++` &nbsp; `x--` | incremento / decremento | Variáveis e atribuição |

Como ligam mais forte que os binários, `-a.b` é `-(a.b)` e `a + b[0]` é
`a + (b[0])`.

**Dentro dos argumentos de uma chamada e dos itens de lista, tupla ou
dicionário, o `(` e o `[` vão colados no valor.** Ali um valor pode seguir
outro sem vírgula (`post("a" b)` são dois argumentos), então `post("total:"
(x + 1))` e `["a" ["b"]]` não dizem se o `(`/`[` é chamada, índice ou o
próximo item. É erro, no `(`/`[`, que pede juntar ou separar com vírgula:

```ps
post("total:" (x + 1))   # SyntaxError: '(' separado por espaco dentro dos argumentos: junte ao valor de antes (chamada) ou separe com ',' (outro argumento)
["a" ["b"]]              # SyntaxError: '[' separado por espaco dentro dos itens: junte ao valor de antes (indice) ou separe com ',' (outro item)
```

Fora disso (num comando, dentro de `( )` de agrupamento, no índice, no corpo
de uma lambda), o espaço antes do `(`/`[` não muda nada.

O valor que segue outro sem vírgula começa com um literal, um nome, `-`, `+`,
`!`, um tipo chamado (`int(`) ou uma das palavras que abrem valor (`not`,
`count`, `to`, `await`, `self`, `post`...). Um `{` nunca: sem vírgula antes
dele, é a vírgula que faltou. A lista exata é a regra `inicio_justaposto` da
[gramática](gramatica.md#as-expressões).

```ps
list l = [1, 2, 1]
post("uns:" count int(1) in l "vazia:" not l)
```
```saida
uns: 2 vazia: False
```

Vírgula esquecida entre itens é erro no item que ficou sem ela, na linha
dele: `faltou ',' entre os itens da lista` (e `... da tupla`, `... entre os
pares do dicionario`). Quando o fechador não existe mais adiante, é o grupo
que ficou aberto, e o erro sai no abridor (`colchete '[' aberto nao foi
fechado`).

---

## 3.12. Atribuição

A atribuição é um **statement**, não uma expressão (não devolve valor e não pode
aparecer no meio de outra expressão). O operador `=` e suas formas aumentadas
(`+=`, `-=`, `*=`, `/=`, `%=`) e os `++`/`--` são cobertos na seção **Variáveis,
escopo e atribuição**. A forma aumentada reaplica o operador binário
correspondente, herdando as regras de tipo desta seção — `x += 1` segue as
mesmas regras de `x + 1`.

---

## 3.13. Resumo

- **Precedência**: ternário < `or` < `and` < `not` < comparação < bitwise
  (`|`<`^`<`&`) < deslocamento < `+`/`-` < `*`/`/`/`%`/`//` < unários <
  `**` < pós-fixados.
- **`/` é sempre real** (dá `flo`); o quociente inteiro é `//` (3.2.3), e a
  potência é `**` ou `pow()` (3.2.3b).
- **`%`** segue o sinal do divisor.
- **`+` concatena mas não coage** — `str` + número é erro; use `str()`/f-string.
- **`==`** compara por valor (numérico entre tipos) e por estrutura
  (list/tup/dict). Comparações são **associativas à esquerda**, não encadeiam.
  `===` e `!==` **não existem** — ver §3.3.1.
- **`and`/`or`** curto-circuitam e devolvem **`bool`** (não o operando).
- **`is`** é verificação de **tipo**; **`in`** é pertinência (substring em
  `str`, chave em `dict`).
- **Bitwise** só entre `int` (bool não conta).
