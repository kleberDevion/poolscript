Este mark down tem alguams specs da linguagem.

> Arquitetura (para quem for mexer no código): lexer (`vm/ps_lexer.c`) →
> parser recursive-descent que produz uma AST (`vm/ps_parser.c`) → compilador
> pra bytecode (`vm/ps_compiler.c`) → máquina virtual (`vm/jinga_vm.c`).
> Tudo em C, sem dependência de runtime externo.
>
> A gramática inteira (os tokens e a sintaxe), conferida contra o parser a
> cada commit: [`linguagem/gramatica.md`](linguagem/gramatica.md).

---

## Índice

1. [Rodando código](#rodando-código)
2. [Comentários](#comentários)
3. [Blocos: `{ }`](#blocos--)
4. [Tipos e variáveis](#tipos-e-variáveis)
5. [Null](#null)
6. [Strings](#strings)
7. [Listas, tuplas e dicionários](#listas-tuplas-e-dicionários)
8. [Unpacking (desempacotamento de tuplas)](#unpacking-desempacotamento-de-tuplas)
9. [Operadores](#operadores)
10. [Controle de fluxo](#controle-de-fluxo)
11. [Funções: `funct`](#funções-funct)
12. [Decoradores: `@`](#decoradores-)
13. [`async` / `await`](#async--await)
14. [Geradores (`yield`)](#geradores-yield)
15. [`try` / `catch` / `finally`](#try--catch--finally)
16. [`match` / `case`](#match--case)
17. [`model`](#model)
18. [`Entity` (classes)](#entity-classes)
19. [`count` / `count each`](#count--count-each)
20. [`using`](#using)
21. [Imports e bibliotecas padrão](#imports-e-bibliotecas-padrão)
22. [Builtins globais](#builtins-globais)
23. [Erros nomeados](#erros-nomeados)
24. [Limitações e comportamentos conhecidos](#limitações-e-comportamentos-conhecidos)

---

## Rodando código

```bash
jinga arquivo.pr       # roda um arquivo
jinga -o nome arquivo.pr   # gera um executável que roda sozinho
jinga -o nome --include:lib.so arquivo.pr   # gera com bibliotecas embutidas (Linux)
jinga -e "<codigo>"    # roda o código direto da linha de comando
jinga build            # roda todos os .pr da pasta atual
jinga --version / -v / -V       # versão do binário
jinga --help    / -h       # ajuda
```

`pool` - e o nome atecessor, continua em uso.

### Compilar: `jinga -o nome arquivo.pr`

Gera um **executável que roda sozinho** — sem o `.pr` ao lado e sem o `jinga`
instalado na máquina de quem roda.

```bash
jinga -o programa programa.pr
./programa um dois        # os argumentos chegam em sys.argv
```

O `-o` vale **antes** do arquivo. Depois do arquivo, tudo é argumento do
programa (`sys.argv`), inclusive o que parece opção do `jinga`: `jinga
programa.pr -o outro` roda `programa.pr` com `['programa.pr', '-o', 'outro']`,
como no Python.

Como é feito: o binário copia **a si mesmo** e gruda o seu programa no fim,
com um rodapé que diz onde ele começa. Na partida, o executável lê o próprio
arquivo, encontra o rodapé e roda o que está embutido. Não há compilador de C
no meio — quem só quer rodar não precisa de toolchain nenhuma.

O que está embutido é o **fonte**: o executável compila pra bytecode na
partida (milissegundos) e roda no mesmo motor que `jinga arquivo.pr` usa —
inclusive o código de máquina que cada funct ganha na primeira vez que roda
(x86-64). A velocidade é a mesma, nem mais, nem menos (ver "Desempenho" em
`docs/Jinga.md`).

**Os módulos vão junto.** Todo `.pr` que o programa alcança por `import` —
vizinho, subpasta (`import sub.pix`), relativo (`from .guarda import x`),
`import *` e lib instalada em `~/.jinga/libs` — é resolvido na compilação
exatamente como o import resolve rodando, e embutido. O executável importa
deles antes de olhar o disco, então roda numa máquina que não tem nem os
fontes nem as libs. Módulos nativos (`os`, `sys`, `jinker`…) já estão na VM.

```bash
jinga -o app main.pr
# gerado: app (3 modulos embutidos)
```

Consequências que valem saber:

- O executável tem o tamanho do `jinga` mais os seus fontes (alguns MB): ele
  leva a VM inteira junto, que é o que o faz rodar sozinho.
- **Recompilar a partir de um executável gerado não funciona** — ele ignora
  argumentos de linha de comando e roda o programa embutido, que é o que se
  espera de um programa compilado. Compile sempre com o `jinga`.
- Fonte que não compila **não vira executável**: o principal e cada módulo
  passam pela conferência inteira do `--check` (tipagem estática inclusive),
  e módulo que não se acha é erro na compilação, com o arquivo e a linha do
  import — não na máquina de quem roda.
- Só **código** é embutido. Arquivo de dados, `.env`, certificado, banco
  SQLite: o programa continua lendo do disco, no caminho que ele mesmo abre.
- O traceback de um erro no executável mostra o **arquivo do fonte** e a
  linha dele (`em banco.pr, linha 5`), lidos do que está embutido.
- O programa embutido não é ofuscado — os fontes estão lá dentro, legíveis.

### Bibliotecas embutidas: `--include:`

O executável normal usa as bibliotecas do sistema de quem roda (glibc, libm,
libgmp e as que um driver carrega). Numa máquina com glibc mais velha que a
da compilação, o loader morre antes do programa (`GLIBC_2.38 not found`).
Para levar as bibliotecas junto no próprio executável:

```bash
jinga -o app --include:libm.so.6:libgmp.so.10 programa.pr
# gerado: app (N bibliotecas embutidas)
```

`--include:` recebe uma lista separada por `:` de sonames (os nomes que o
loader do sistema conhece, como `libm.so.6` ou `libpq.so.5`) ou caminhos de
`.so`; a opção pode ser repetida. A compilação puxa as dependências das
bibliotecas pedidas recursivamente e embute também o núcleo do glibc (libc,
libm, libpthread, libdl, librt, resolv, NSS), o `ld-linux` e o runtime do
próprio `jinga`.

O resultado é um script de shell autoextraível: na primeira execução ele tira
esse pacote para o cache do usuário (`$XDG_CACHE_HOME/jinga/exe/...`, ou
`~/.cache/jinga/exe/...`, com queda para `$TMPDIR/jinga-exe-<uid>` se não
houver casa) e executa o `jinga.bin` com o `ld-linux` embutido apontando
`--library-path` para as bibliotecas extraídas. Nada é instalado ou alterado
no sistema; as execuções seguintes reaproveitam o cache. `sys.argv[0]`, o
traceback e a recarga continuam sendo os do executável que você chamou.

A opção vale só com `-o` ou `compile` (`jinga compile programa.pr -o app
--include:libm.so.6`), e só no Linux de 64 bits — é de lá que vêm o `ld-linux`
e as `.so`. Em outro sistema o comando recusa. Sem `--include:` o `-o`
continua gerando o binário único de sempre.

Chamar `jinga` **sem nenhum argumento** imprime a ajuda.

O **REPL não existe** neste binário: `jinga repl` responde
`o REPL interativo ainda nao esta no binario C (precisa de estado persistente
na VM)` e aponta as duas formas acima.

---

## Comentários

```ps
# comentário de linha 

"""
comentário de bloco,
pode ter várias linhas
"""
```

---

## Blocos: `{ }`

Os exemplos desta seção pressupõem:

```ps contexto
int nota = 8
```

```pyrite
if (nota >= 9) {
    post("Excelente!")
} elif (nota >= 7) {
    post("Bom!")
} else {
    post("Reprovado")
}
```

```ps
if (nota >= 9)
{
    post("Excelente!")
}
else
{
    post("Reprovado")
}
```

```ps
d = { "a": 1, "b": 2 }     # dicionário
s = "abcdef"[1:3]          # fatia
Entity P { nome: str }   # campo tipado
```

## Tipos e variáveis

```ps
x = 10                 # sem tipo escrito — o tipo fica fixado na 1ª atribuição
str nome = "Pool"       # tipada — só aceita valor desse tipo
int idade = 20
flo altura = 1.75
bool ativo = True
```

Tipos primitivos: `str`, `int`, `flo`, `bool`; e mais `char`, `long`, `list`,
`dict`/`json`, `tup`, `byte`, `Object`. Atribuir um valor incompatível a uma
variável tipada é erro (`AttributedValueError`) — **não há conversão
implícita**: `int n = "7"` é erro, `int("7")` é a conversão.

Bytes crus têm literal próprio: `b"\x89PNG\r\n\x1a\n"` (qualquer byte, `\xHH`
é um byte, `\0` vale; `br"..."` é cru). O tipo é `byte` — `byte x = b"a"`,
`x is byte` — e `bytes` é o módulo de conversões (`bytes.fromhex`, `bytes.new`).
Detalhes em [bytes](bytes/bytes.md).

> Esta seção dizia que `int x = 1` seguido de `str x = "a"` troca o tipo em
> silêncio. Não troca: o motor recusa com `AttributedValueError: variável x já
> foi declarada como int e não pode ser redeclarada como str` (rc 2). Repetir
> o mesmo tipo (`int x = 2`) é permitido.

`input()` sempre devolve `str`; ao declarar com tipo (`int n = input()`) o
valor é convertido automaticamente (e falha com erro claro se não for
conversível).

No **fim da entrada** (EOF — o outro lado fechou, ou a entrada veio de um
arquivo que acabou), `input()` devolve **`Null`**, não `""`. Uma linha vazia de
verdade continua devolvendo `""`, então dá pra distinguir as duas e um laço de
leitura sabe onde parar:

```ps
while True {
    linha = input()
    if linha == Null {
        break          # acabou a entrada
    }
    post("li:", linha)
}
```

### Palavras reservadas não podem virar nome

Uma palavra reservada é recusada onde um nome seria **ligado** —
variável, parâmetro, `funct`, `Entity`, `model`, campo, variável de loop, de
`catch`, de `global` e alvo de desempacotamento:

```ps
if = 5                       # erro: 'if' é palavra reservada
funct f(while) { ... }       # erro: 'while' é palavra reservada
for each return in xs { }    # erro: 'return' é palavra reservada
int count = 0                # erro: 'count' é palavra reservada (nome de variavel)
dict post = {}               # erro: 'post' é palavra reservada (nome de variavel)
funct f(int count) { ... }   # erro: 'count' é palavra reservada (nome de parametro)
```

Com tipo na frente vale o mesmo, e o erro aponta o nome: `'count' e palavra
reservada da linguagem e nao pode ser usada como nome de variavel` (antes
saía "dois comandos na mesma linha", e no parâmetro o erro acusava o tipo).

`base` entra na lista mesmo não sendo keyword: é o pai dentro de um método
(`base().__init__(...)`, `base(Pai).metodo(...)`), então ligá-la a um nome
quebrava `base(...)` — antes
`base = 5` era aceito sem erro e só estourava depois, como
`NameError: name 'base' is not defined`.

---

## Null

Quatro grafias equivalentes, todas o mesmo valor:

```texto
Null   Null   Null   Null
```

`Null` só é igual a `Null`: `Null == 0` é **`False`**, e o mesmo vale para
`False` e `""`. Comparação de magnitude (`<`, `>`, `<=`, `>=`) com `Null`
**levanta** `TypeError` — devolver `False` sem erro fazia `if x > 0` com `x` nulo
cair no `else` sem avisar. `post(Null)` imprime **`Null`**, com inicial
maiúscula — igual a `True` e `False`.

> Esta seção dizia que `Null == 0` é `True` e que magnitude com `Null` é sempre
> `False`. As duas mudaram.

---

## Strings

```ps
"aspas duplas"
'aspas simples'
```

Escapes reconhecidos: `\n \t \r \\ \" \'`. **Qualquer outro** `\X` (ex.: `\U`,
`\l`, `\A`) **mantém o backslash** e avisa com
`SyntaxWarning: sequencia de escape invalida '\U' — a barra fica no texto`;
o texto guarda `\U`. Caminhos do Windows ainda pedem cuidado (`\t`, `\n` etc.
continuam sendo escapes), então use **string raw**:

```texto
r"C:\Users\ana\documentos"
```

Os exemplos abaixo pressupõem:

```ps contexto
str nome = "Pool"
int grau = 25
```

**String multi-linha** — aspas simples **triplas** (`'''...'''`), combina com
`f`/`r`. Aspas duplas triplas (`"""`) já são comentário de bloco (ver
[Comentários](#comentários)), por isso multi-linha usa `'''` e não `"""`:

```ps
str sql = '''SELECT *
FROM users
WHERE ativo = 1'''

f'''Olá {nome}!
Segunda linha.'''

r'''C:\Users\nome
sem processar escape'''
```

**f-string** (interpolação com chaves — aspas simples e duplas valem igual,
como em qualquer string):

```ps
grau = 25
post(f"Clima: {grau} graus")
post(f'Clima: {grau} graus')     # mesma coisa
```

**Concatenação com interpolação** (sem `f`, útil em `post(...)` com vários
argumentos espaçados — chamadas em Jinga aceitam argumentos separados só
por espaço, sem vírgula; o `(` e o `[` é que vão colados no valor, porque
separados por espaço ali eles não dizem se são chamada, índice ou o próximo
argumento, e isso é erro — ver linguagem 3.11):

```ps
post("Clima: " {grau} " graus")
```

**String colorida** (ANSI 24-bit), hex de **exatamente 3 ou 6 dígitos** ou
nome conhecido:

```ps
post(<red>"alerta")
post(<2196f3>"azul")
post(<fff>"branco")
```
Nomes disponíveis: `red, green, blue, yellow, cyan, magenta, white, black,
purple, orange, pink, gray, grey, lime, teal`. Um hex de 4 ou 5 dígitos, ou um
nome desconhecido, **não** é tratado como cor — o `<` volta a ser o operador
"menor que".

---

## Listas, tuplas e dicionários

```ps
lista = [1, 2, 3]
tupla = (1, 2, 3)            # imutável
dicionario = {"a": 1, "b": 2}
```

Slices: `lista[1:3]`, `lista[::-1]`, etc. Índice fora do intervalo **levanta**
`IndexError`, nomeando o tipo: `list index out of range`. (Até 28/08 ele
devolvia `Null` com um aviso não capturável — ver
`docs/exceptions/exceptions.md`.)

Builtins de lista: `addEnd(l, v)`, `removeEnd(l)`, `addStart(l, v)`,
`removeStart(l)` (em lista vazia, `removeEnd`/`removeStart` retornam `Null`).

---

## Unpacking (desempacotamento de tuplas)

Atribuição múltipla a partir de uma lista/tupla/string do lado direito:

```ps
a, b = 1, 2                  # múltiplo direto
a, b = b, a                  # swap — o lado direito é avaliado por INTEIRO
                              # antes de qualquer variável ser escrita
lista = [1, 2, 3]
a, b, c = lista               # a partir de uma variável
a, (b, c) = 1, (2, 3)         # aninhado
a, b = "hi"                   # string também é iterável: a="h", b="i"
```

**Star / rest**:

```ps
a, *resto = [1, 2, 3, 4]      # a=1, resto=[2, 3, 4]  (resto é sempre list)
*inicio, z = [1, 2, 3, 4]     # inicio=[1, 2, 3], z=4
a, *meio, z = [1, 2, 3, 4, 5] # a=1, meio=[2, 3, 4], z=5
a, = [5]                      # vírgula final — desempacota 1 elemento
```

Regras:
- No máximo **um** `*alvo` por nível de aninhamento — dois `*` no mesmo nível
  é erro de sintaxe.
- `*resto = [...]` **sem vírgula nenhuma** é erro de sintaxe — precisa de
  `*resto, = [...]`.
- Aridade errada levanta `ValueError`, e a mensagem diz os DOIS números, por
  isso resolve sozinha:
  `a, b = [1, 2, 3]` → `too many values to unpack (expected 2)`;
  `a, b, c = [1, 2]` → `not enough values to unpack (expected 3, got 2)`;
  com estrela, `a, b, *c = [1]` → `not enough values to unpack (expected at
  least 2, got 1)`.
- Lado direito que não é lista/tupla/string (`a, b = 5`) levanta
  `TypeError`.
- Cada alvo (novo ou já existente no escopo) segue a mesma semântica da
  atribuição simples: cria se não existir, sobrescreve se já existir.

**Fora do escopo (não suportado):** `self.x`/`obj.y` como alvo de unpacking;
unpacking em declaração tipada (`str a, b = ...`). No `for each` o unpacking
vale: `for each k, v in d.items() { ... }`.

---

## Operadores

```texto
+  -  *  /  %          # aritméticos
+= -= *= /= %=          # atribuição composta
++  --                  # incremento/decremento (só em variáveis)

==  !=                  # igualdade (`===`/`!==` foram REMOVIDOS: nunca foram
                        #  estritos, compilavam pro mesmo opcode do `==`)
<  >  <=  >=            # magnitude

and  or  not            # lógicos (também aceitam && / || como sinônimos)
is  is not  not is      # comparação de tipo/identidade (`x is int`, `x is not Null`)
in  not in              # pertencimento (`v in lista`, `v not in lista`)

|  ^  &  ~  <<  >>      # bitwise — só entre int (bool/flo/str dão erro)
```

Os bitwise, do mais fraco pro mais forte:
`|`, `^`, `&`, `<<`/`>>`. Ligam mais forte que comparação e mais fraco que
`+`/`-`, então `2 + 3 << 1` é `(2 + 3) << 1` = `10`. `~` é unário.

---

## Controle de fluxo

```ps
if (cond) { ... } elif (cond2) { ... } else { ... }

while (cond) {
    ...
    break
    continue
}

for each item in iteravel {
    ...
}
```

`for each` aceita um nome ou vários, desempacotando cada item
(`for each k, v in d.items()`). Itera listas, tuplas, strings (char a char) e
geradores.
`break`/`continue` funcionam normalmente mesmo dentro de um `if` aninhado no
corpo do loop.

---

## Funções: `funct`

A função se declara com `funct` — é a única palavra. `action` e `reaction`
saíram da linguagem e são erro de sintaxe (referência §6.1):

```ps
funct soma(a, b) {
    return a + b
}

funct saudacao(nome="Visitante") {   # parâmetro com default
    return "Olá, " + nome
}
```

**Tipo de retorno** (`str funct`, `int funct`, `Pessoa funct`…): todo `return`
e toda saída (`post`, stdout, arquivo) da funct têm que ser desse tipo —
conferido antes de rodar. `int`/`bool` têm, além disso, o sentinela de erro:
em vez de propagar a exceção, devolvem um valor (útil para handlers de rota) —
e o erro sai junto no stderr, com o traceback, em vez de sumir:

```ps
int funct f() { return 1 % 0 }
post(f())     # 500 (e o ZeroDivisionError sai no stderr)

bool funct g() { return (1 % 0) == 0 }
post(g())     # False
```

Sem tipo de retorno declarado, o erro propaga normalmente (pode ser pego com
`try/catch`).

**Lambda / função anônima**: `funct(params) { ... }` sem nome, atribuível a
uma variável.

**Variádicos**: `*args` recebe os posicionais que sobraram numa tup, `**kwarg`
os nomeados sem parâmetro num dict; vêm depois dos parâmetros comuns, sem tipo
e sem padrão. Na chamada, `f(*lista)` e `f(**dict)` espalham (referência
§6.2.4):

```ps
funct f(a, *args, **kwarg) {
    post(a, args, kwarg)
}
f(1, 2, x=3)                # 1 (2,) {'x': 3}
f(*[1, 2], **{"x": 3})      # 1 (2,) {'x': 3}
```

**Modificadores colados** `static` e `nonnull`: vêm na cabeça da declaração,
em qualquer ordem com o tipo, o `async` e a visibilidade. `static` faz o método
pertencer ao tipo (`Tipo.metodo(...)`, sem instanciar); `nonnull` recusa
argumento `Null`:

```ps
nonnull funct precisa(v) {
    return v
}
precisa(Null)   # RuntimeError: nonnull: parametro 'v' em 'precisa' nao pode ser Null
```

As grafias antigas `@static` e `@NonNull` **saíram** (2026-12-09): usá-las
como decorador dá `NameError` na linha do `@`.

**`global`**: dentro de uma `funct`, declara que um nome se
refere à variável do escopo global — leituras e escritas passam a atingir
direto o global, em vez de criar/usar uma variável local:

```ps
contador = 0

funct incrementar() {
    global contador
    contador = contador + 1
}

incrementar()
incrementar()
post(contador)   # 2
```

Também funciona para criar uma variável global que ainda não existe:

```ps
funct registrar() {
    global total_visitas
    total_visitas = 1
}

registrar()
post(total_visitas)   # 1 — visível fora da funct também
```

---

## Decoradores: `@`

Um `@nome` na linha antes de uma `funct` (ou de uma `Entity`) entrega a
declaração a um **decorador**. Um é resolvido na compilação — `@dataentity`
(`static` e `nonnull` são modificadores colados, não decoradores desde
2026-12-09). Todo outro decorador
é uma expressão sua, com um protocolo só:

- **Com parênteses é chamada** (`@app.route("/x")`, `@log()`); **sem
  parênteses é o valor** (`@log` é a própria funct `log`).
- Se o valor tem **`.register(f)`**, o motor chama `register(funct)` e o nome
  continua sendo a funct (é o registrador do jinker; uma Entity sua pode ter
  o mesmo método).
- Senão, se é **chamável**, o motor chama `decorador(funct)` e o nome passa a
  valer **o que ele devolveu** (`Null` mantém a funct). É assim que um
  decorador envolve ou registra, sem Entity nenhuma.
- Qualquer outro valor é `TypeError`; nome inexistente é `NameError` na linha
  do `@`; `@x` sem nada embaixo é `SyntaxError`. Nada é engolido.

```ps
funct log(f) {
    funct w() {
        post("antes")
        return f()
    }
    return w
}

@log
funct h() {
    return 1
}
post(h())     # antes / 1

rotas = {}
funct rota(caminho) {
    funct registra(f) {
        rotas[caminho] = f
    }
    return registra
}

@rota("/x")
funct index() {
    return "ok"
}
post(index(), rotas["/x"]())    # ok ok
```

Decoradores empilham (`@a` sobre `@b` sobre `h` dá `a(b(h))`). Em cima de
`Entity` e de método de Entity o decorador só **registra**. Detalhes, as três
posições e os exemplos de biblioteca:
[linguagem/14-decoradores.md](linguagem/14-decoradores.md).

---

## `async` / `await`

`async funct` roda em uma fibra e devolve um **future** (`type(f)` é
`future`). O corpo **começa na chamada** e corre até o primeiro ponto em que
cede (`sleep`, I/O, `await`); aí a chamada volta com o future:

```ps
async funct lenta(n) {
    sleep(0.3)
    return n
}

f = lenta(1)          # roda até o sleep e volta com o future
post(await f)          # espera o resultado
```

Semântica (detalhes em `docs/linguagem/06-funcoes.md` §6.8):

- Duas ou mais chamadas `async` disparadas antes de qualquer `await` rodam
  **concorrentes** (não seriado).
- A tarefa anda sempre que o programa principal **espera**: no `await`, no
  `gather`, no `sleep` e na I/O dele. No fim do programa, tarefa pendente não
  é esperada.
- Exceção **antes** do primeiro ponto de cedência sobe na própria chamada;
  **depois**, sobe no `await` — ou, se ninguém aguardou, sai no stderr no fim
  do programa. O tipo original é PRESERVADO: um `raise ValueError(...)` dentro
  da funct chega como `ValueError` no `catch`, não convertido em outra coisa.
  A linha do erro é a do `raise`: no traceback, no aviso da tarefa sem
  `await` e no `e` do `catch`.
- `gather` espera **todas**, mesmo quando uma falha: depois levanta o erro da
  primeira que falhou (na ordem dos argumentos), com as outras na frase
  (`tarefa 1 (linha 3); mais 1 tarefa do gather falhou: Quebrou: tarefa 2
  (linha 3)`). Nenhuma sai depois como tarefa sem `await`.
- `await` numa **lista** (ou tupla) é o mesmo `gather`: aguarda todos os
  futures da lista (misturados com valores já prontos) e devolve a lista de
  resultados; com erro, a mesma regra do `gather`, e a frase diz `do await`.
- `await` encadeado (uma `async funct` chamando/aguardando outra `async
  funct`) e recursão assíncrona funcionam normalmente. A tarefa criada dentro
  de outra também começa na chamada e, quando cede, volta pra tarefa que a
  criou.
- Métodos `async` dentro de `Entity` funcionam e acessam/mutam `self`
  normalmente.
- `await valor_comum` (não-future) é pass-through — devolve o valor como
  está, não é erro.
- O future **não tem** API de baixo nível: `f.done()` e `f.result(timeout=)`
  não existem (`AttributeError: 'future' object has no attribute 'result'`).
  A única forma de pegar o valor é `await`.
- `async int funct`/`async bool funct` aplicam a mesma conversão de
  erro→sentinela (500/False) que a versão síncrona, só que dentro da thread.

---

## Geradores (`yield`)

Qualquer `funct` que contenha `yield` em qualquer lugar do corpo (inclusive
dentro de `if`/`while` aninhados) vira um gerador automaticamente — chamá-la
não executa o corpo na hora, devolve um objeto iterável:

```ps
funct contar(n) {
    i = 0
    while (i < n) {
        yield i
        i = i + 1
    }
}

for each v in contar(3) {
    post(v)      # 0, 1, 2
}
```

`break` (ou `return`, ou erro) no `for each` que criou o gerador no cabeçalho
para de puxar valores e **fecha** o gerador: o resto do corpo da geradora não
roda, mas o `finally` e o `using` abertos nela rodam. O gerador guardado numa
variável continua consumível depois do `break`; o que sobrar suspenso com
`finally`/`using` aberto fecha no fim do programa (`docs/linguagem/06-funcoes.md`
§6.7).

---

## `try` / `catch` / `finally`

Um `try` leva um ou mais `catch`, um `finally`, ou os dois — `try { ... }
finally { ... }` sem `catch` vale: o `finally` roda e o erro, se houver,
propaga depois dele. Só `try` sozinho é erro de sintaxe.

```ps
try {
    x = 1 / 0
} catch (ZeroDivisionError e) {
    post("division by zero:", e)
} catch (TypeError e) {
    post("tipo errado:", e)
} catch (e) {
    post("qualquer outro erro:", e)
} finally {
    post("sempre roda")
}
```

- `catch (Tipo nome)` só entra se o `code` do erro bater com `Tipo` (ver
  [Erros nomeados](#erros-nomeados)).
- `catch (nome)` sem tipo captura qualquer erro.
- `finally` sempre executa, com ou sem erro, e mesmo se nenhum `catch` bateu
  (nesse caso o erro original é relançado depois do `finally`, com o mesmo
  tipo e o traceback até a linha do `raise`). Saindo do `try` por `return`,
  `break` ou `continue`, ele roda uma vez e o `try` deixa de valer.
- `try`/`catch` podem ser aninhados; um erro não capturado por um `catch`
  interno propaga para um `try` externo.

`raise "mensagem"` levanta um erro genérico com essa mensagem.

---

## `match` / `case`

O exemplo pressupõe:

```ps contexto
Object valor = 200
```

```ps
match valor {
    case 200 {
        post("ok")
    }
    case "Sabado" | "Domingo" {
        post("fim de semana")
    }
    case v if v < 50 {
        post("barato")
    }
    case _ {
        post("outro")
    }
}
```

- `case A | B | C:` casa qualquer um dos valores.
- `case nome if condicao:` faz *binding* do valor em `nome` e só casa se a
  guarda for verdadeira.
- `case _:` é o coringa (default).
- Se nenhum `case` bater, o `match` simplesmente não faz nada (não é erro).

---

## `model`

Valida a estrutura de um dict (tipicamente um JSON recebido):

```ps
model Usuario() {
    nome: str(length=60)
    idade: int(length=3)
    ativo: bool
}

data = {"nome": "ana", "idade": 20, "ativo": True}

if (data == Usuario) {
    post("Dados válidos!")
} else {
    post("Dados inválidos!")
}
```

Campo ausente, tipo errado, ou string/int que excede o `length` declarado →
inválido. Tipos aceitos: `str`, `int`, `flo`, `bool`, `list`, `dict` e o nome
de outro `model` (aninhado). Os parâmetros entre parênteses validam o
**dado**: `length=N`, `regex="…"`, `in=[…]`, `not_in=[…]`, `min=N`, `max=N`,
`optional=True`, `of=T` (item da lista) — detalhe em
[08-model-e-enum](linguagem/08-model-e-enum.md).

---

## `Entity` (classes)

`Entity`, `class` e `Class` são **a mesma keyword** — três grafias do mesmo
recurso. Podem se misturar no mesmo arquivo e herdar entre si sem restrição.
Daqui pra frente o texto usa `class`, mas tudo vale igual para os três.

### Declaração e instância

```ps
class Animal {
    funct __init__(self, nome) {
        self.nome = nome
    }
    funct falar(self) {
        return f"{self.nome} faz um som"
    }
}

a = Animal("Bicho")     # chama __init__ automaticamente
post(a.nome)            # Bicho
post(a.falar())         # Bicho faz um som
```

Regras concretas:

- **Sem herança, sem parênteses**: `class Animal {`; os parênteses só entram
  com a classe-pai (`class Cachorro(Animal) {`). `class Animal()` é erro.
- **`__init__` é opcional.** Sem ele, a instância nasce sem atributos e você
  os cria depois (`obj.x = ...`) ou só usa os métodos.
- **Todo método declarado precisa de `self` como primeiro parâmetro** — é o
  próprio objeto. Chamar `obj.metodo(a, b)` injeta `self` automaticamente; você
  passa só `a, b`. Um método sem `self` é erro em tempo de execução.
- **Atributos vivem em `self.x`.** Não existe declaração prévia de campos (a
  não ser via `@dataentity`, abaixo) — atribuir `self.x = valor` dentro de
  qualquer método cria/atualiza o atributo.
- **`post(obj)`** imprime `<NomeDaClasse {atributos}>`.

### `private` / `public` — encapsulamento

Um campo ou método pode ser marcado `private` (ou `public`, que é o **default**).
Membro `private` só é acessível **de dentro da própria classe** — o código
escrito no corpo dela: os métodos, a lambda e a funct aninhada escritas neles,
o inicializador de `static` e o decorador do corpo. Tentar ler, escrever ou
chamar de fora levanta erro, por qualquer caminho (a instância, o nome da
classe num `private static`, o nome solto na filha, `base()`), e o `--check`
acusa antes de rodar quando o resultado é certo:

```ps
Entity Conta {
    private saldo: int = 0          # só a própria classe mexe
    public dono: str = "kleber"     # público (igual a não pôr nada)

    public funct deposita(self, v) {
        self.saldo = self.saldo + v   # OK: dentro da classe
        return self.saldo
    }
    private funct _log(self) { return "interno" }   # só a classe chama
}

c = Conta()
post(c.deposita(100))   # 100  — via método público
post(c.dono)            # kleber — público
post(c.saldo)           # RuntimeError: 'saldo' é private de Conta
c._log()                # RuntimeError: 'private'
c.saldo = 9             # RuntimeError: escrita em private de fora
```

- **Default é público** — código sem modificador funciona como sempre.
- Encapsulamento é **disciplina de código**, não blindagem de segurança: não
  protege contra debugger, dump de memória ou processo externo lendo a RAM
  (nenhuma linguagem faz isso — nem o `private` do Java). Serve pra forçar o
  acesso pela API pública, não pra esconder segredo de um atacante com acesso à
  máquina.
- Campo `private` precisa ser **declarado tipado** no corpo (`private x: tipo`);
  atributos criados só por `self.x = ...` num método são públicos.
- Com herança, decide a **declaração que o nome alcança** (a primeira classe
  que o declara, na ordem de busca de método): a filha pode declarar público
  um nome que é `private` no pai, e a frase cita a classe que declara o
  private (`acesso negado: 'x' e private de Pai`).
- `private funct __init__` só deixa construir de dentro da classe (fábrica,
  singleton): `C()` de fora é acesso negado (07-entity §7.6).

### Herança simples e `base()`

`base()` é o pai (o `super` de outras linguagens): `base().__init__(...)` roda o
`__init__` dele com o `self` atual, `base().metodo(...)` chama a versão do
pai de qualquer método (mesmo sobrescrito) e `base().campo` lê um campo
(static do pai, ou da instância). Vale em qualquer método com `self`.

Os exemplos abaixo pressupõem a `class Animal` de cima:

```ps contexto
class Animal {
    funct __init__(self, str nome) {
        self.nome = nome
    }
    funct falar(self) {
        return f"{self.nome} faz um som"
    }
}
```

```ps
class Cachorro(Animal) {
    funct __init__(self, nome, raca) {
        base().__init__(nome)          # executa Animal.__init__(self, nome)
        self.raca = raca    # e aí adiciona o atributo próprio
    }
    funct falar(self) {      # sobrescreve o falar do pai
        return f"{self.nome} ({self.raca}) late"
    }
}

c = Cachorro("Rex", "vira-lata")
post(c.falar())     # Rex (vira-lata) late
post(c.nome)        # Rex   — atributo herdado, criado pelo base().__init__()
```

Método **não sobrescrito** é herdado direto — `Gato` abaixo não define
`falar`, então usa o do `Animal`:

```ps
class Gato(Animal) {
    funct __init__(self, nome) {
        base().__init__(nome)
    }
}

post(Gato("Felix").falar())   # Felix faz um som   (veio de Animal)
```

Cadeia de qualquer profundidade funciona; cada nível chama o `base()` do seu
pai imediato:

```ps
class Base {
    funct __init__(self, x) {
        self.x = x
    }
}
class Meio(Base) {
    funct __init__(self, x, y) {
        base().__init__(x)          # Base.__init__
        self.y = y
    }
}
class Topo(Meio) {
    funct __init__(self, x, y, z) {
        base().__init__(x, y)       # Meio.__init__
        self.z = z
    }
}

t = Topo(1, 2, 3)
post(t.x, t.y, t.z)      # 1 2 3
```

### Herança múltipla e `base(Pai)`

Com mais de um pai, `base()` sem nome é erro (`base() com mais de um pai:
diga qual, base(Motor) ou base(Roda)`): o nome do pai vai dentro dos
parênteses. `base(Pai)` também serve pra mirar um avô numa cadeia.

```ps
class Motor {
    funct __init__(self, cavalos) {
        self.cavalos = cavalos
    }
}
class Roda {
    funct __init__(self, qtd) {
        self.qtd_rodas = qtd
    }
}

class Carro(Motor, Roda) {
    funct __init__(self) {
        base(Motor).__init__(300)     # mira Motor, passa 300
        base(Roda).__init__(4)        # mira Roda, passa 4
        self.tipo = "esportivo"
    }
}

c = Carro()
post(c.cavalos, c.qtd_rodas, c.tipo)   # 300 4 esportivo
```

`base(X)` com X que não é ancestral é erro na declaração (`'X' nao e pai de
'Carro' (pais: Motor, Roda)`); `base(Pai)` sem `.membro` depois, e a forma
antiga `base(args)`, acusam a forma certa (`base(Pai) precisa de um membro:
base(Pai).__init__(...) ou base(Pai).metodo(...)`). Escrever por `base` é
erro (`base().x = 1` → `atribua pelo self: self.x = ...`), e o `private` do
pai continua invisível pro filho. Os detalhes estão em
[07-entity §7.5.2](linguagem/07-entity.md).

Resolução de métodos (não-`__init__`) na herança múltipla é **esquerda-para-
direita**: `class C(A, B)` procura o método primeiro em `C`, depois em `A` (e
toda a cadeia de `A`), depois em `B`. O primeiro encontrado vence.

### `static` — método sem instância

Método com o modificador `static` colado na cabeça é chamado direto na classe,
sem criar objeto e sem `self`:

```ps
class Util {
    static funct dobro(n) {
        return n * 2
    }
}

post(Util.dobro(21))    # 42   — sem instanciar Util
```

Chamar um `static` pela instância é erro: `funct 'dobro' e static: chame pela
Entity (Tipo.dobro(...)), nao pela instancia`.

Dentro da classe (corpo, método `static` ou método comum) o `static` — campo
ou método, da classe ou de um pai — é alcançado pelo **nome solto**: `dobro(21)`
num método de `Util` é `Util.dobro(21)`, com a aridade conferida antes de
rodar. Método comum não: `m()` solto é `NameError`, ele é `self.m()`
(07-entity §7.4.1).

O campo `static` tem **um dono**, a classe que o declara: `K.n = v`,
`self.n += 1`, `obj.n = v` e `Filha.n = v` gravam todos nele, e o tipo escrito
na declaração é conferido em toda escrita (`campo n de K esperava int,
recebeu str`). `base().metodo_static(...)` chama o static do pai sem
instância.

### `nonnull` — barra argumentos Null

Com `nonnull` na cabeça, a chamada falha se qualquer argumento recebido for
`Null`.

```ps
class Calc {
    funct __init__(self) {
        self.total = 0
    }
    nonnull funct somar(self, valor) {
        self.total = self.total + valor
        return self.total
    }
}

c = Calc()
c.somar(5)        # ok
c.somar(Null)     # RuntimeError: nonnull: parametro 'valor' em 'somar' nao pode ser Null
```

**Escopo:** `nonnull` vale em todo lugar — chamada de método
(`obj.metodo(...)`), método `static`, função solta e também o `__init__`
durante a instanciação:

```ps
class I {
    nonnull funct __init__(self, dono) {
        self.dono = dono
    }
}
I(Null)     # RuntimeError: nonnull: parametro 'dono' em '__init__' nao pode ser Null
```

E rejeita um **default** que seja `Null`, porque a checagem roda depois do
prólogo, com os defaults já aplicados:

```ps
nonnull funct d(v=Null) {
    return v
}
d()         # RuntimeError: nonnull: parametro 'v' em 'd' nao pode ser Null
```

### `@dataentity` — `__init__` automático + conversões

Gera o `__init__` sozinho a partir de campos tipados declarados no corpo (no
formato `nome: tipo`, opcionalmente `nome: tipo = default`). Precisa importar
de `datasentity`:

```ps
from datasentity import dataentity, asdict, astuple, aslist, asjson

@dataentity
class Pessoa {
    nome: str
    idade: int = 18        # default opcional
}

p = Pessoa(nome="Ana", idade=30)    # __init__ gerado — aceita kwargs
q = Pessoa(nome="Léo")               # idade cai no default 18

post(asdict(p))     # {"nome": "Ana", "idade": 30}
post(astuple(p))    # ("Ana", 30)
post(aslist(p))     # ["Ana", 30]
post(asjson(p))     # string JSON
post(q.idade)       # 18
```

Detalhes de `@dataentity`:

- Campos **sem default** viram argumentos obrigatórios; passar menos que o
  necessário é erro.
- Se você declarar seu **próprio** `__init__` no corpo, ele tem prioridade — o
  automático só é gerado quando não há `__init__` escrito à mão.
- `asdict`/`astuple`/`aslist`/`asjson` seguem a **ordem de declaração** dos
  campos.

---

## `count` / `count each`

Os exemplos desta seção pressupõem:

```ps contexto
list nums = [1, 7, 2, 7, 3, 7]
```

Operador multifuncional para contar/checar ocorrências em coleções, strings e
números. Três formas equivalentes:

```ps
count int(7) in nums          # prefixo
int(7) count in nums          # infixo
count int in nums             # sem valor — conta todos do tipo
```

`count` devolve `int` (`0` é falsy, funciona direto em `if`).

**Bloco contador** — itera as ocorrências, definindo `_match`, `_index`,
`_count` a cada uma:

```ps
count each int(7) in nums {
    post(_index)
}
```

Dentro do bloco, `return;` (vazio) **acumula** e devolve o total ao final
para a `funct` que envolve o `count each`; `return valor` interrompe
imediatamente (curto-circuito) e devolve `valor`. Fora de funct (no topo do
arquivo) o `return` é erro de sintaxe antes de rodar: `'return' fora de funct`.

---

## `using`

Gerenciador de contexto — fecha o recurso automaticamente ao sair do bloco
(mesmo em caso de erro):

```ps
using open("arquivo.txt", "w") as f {
    f.write("linha 1\n")
}
# arquivo já está fechado aqui
```

---

## Imports e bibliotecas padrão

```ps
import os
from os import getenv
PUSH os GET getenv        # forma alternativa
import os as sistema      # alias
```

Arquivo `.pr` pelo caminho, entre aspas — relativo à pasta do arquivo que
importa (ver [`docs/linguagem/09-imports.md`](linguagem/09-imports.md) §9.4):

```ps sem-rodar: ilustra caminhos relativos; os arquivos do exemplo não existem
import '../pacote/modulo.pr'          # liga `modulo`
from './irmao.pr' import w
import 'sub/meu-mod.pr' as mm         # nome que não serve de variável: use `as`
import 'json'                         # sem barra e sem extensão: nome de módulo
```

Libs embutidas (lazy-loaded, só carregam quando importadas) — a lista sai de
`jinga --metadata` (campo `modulos`):

`os, sys, json, date, regex, dotenv, jwt, hash, bytes, sqlite3, mail,
request, qrcode, psodbc, jinker, sockets, datasentity`.

Os apelidos **não existem**: `import db`, `import requests`, `import qr` e
`import dataentity` são `ImportError` — os nomes são `psodbc`, `request`,
`qrcode` e `datasentity`. A `manpu` (e o apelido `mp`) saiu no 19.0.0:
`import manpu` também é `ImportError`.

### `private` no módulo — o que não sai pelo import

Qualquer declaração do **topo do arquivo** aceita `private` (e `public`, o
default): funct, class, model, enum e variável (`private x = 1`, `private int
n = 1`, `private a, b = 1, 2`). Dentro do arquivo o nome funciona como
qualquer outro; de fora, `m.x`, `from m import x` e o `*` não o alcançam:

```ps
# lib.pr
private x = 5
private funct f() { return x }
pub = 9

# main.pr
import lib
post(lib.pub)        # 9
post(lib.x)          # AttributeError: module 'lib' has no attribute 'x' (existe, mas é private: declarada em lib.pr, linha 1)
```

O erro sai **antes de rodar** (`--check` e o `jinga` barrado pela tipagem,
com o quadro da declaração na lib) e rodando (o traceback termina com
`'x' e private: declarada em lib.pr, linha 1` e a linha do fonte). `private`
fora do topo do arquivo e do corpo da Entity é erro (`'private' aqui nao tem
efeito…`), porque ali não esconderia nada. Detalhes em
[`docs/linguagem/09-imports.md`](linguagem/09-imports.md) §9.2.

Referência completa de cada lib

| Lib | Doc |
|---|---|
| `os`, `dotenv`, `mail`, `date`, `request` (+ lambda/map/filter) | [`docs/libs_utilitarias.md`](libs_utilitarias.md) |
| `jinker` (servidor HTTP) | [`docs/jinker.md`](jinker.md) |
| `psodbc` (SQLite/Postgres/MySQL/Mongo) + `sqlite3` (acesso direto) | [`docs/psodbc.md`](psodbc.md) |
| `hash`, `jwt` | [`docs/hash_jwt.md`](hash_jwt.md) |
| `json` | [`docs/json.md`](json.md) |
| `regex` | [`docs/regex.md`](regex.md) |
| `qrcode` | [`docs/qrcode.md`](qrcode.md) |
| `sys` | [`docs/sys.md`](sys.md) |
| `datasentity` | [`docs/datasentity.md`](datasentity.md) |
| `Parsing` | [`docs/parsing.md`](parsing.md) |

`Parsing` (conversões de tipo seguras) é lib como as outras: `import Parsing`
(até a versão 16.2.14 ele nascia ligado, sem import) — ver `docs/parsing.md`.

Não existem módulos "stub" (de fachada): módulo que não faz nada não é
módulo. Importar um nome que não existe é `ImportError`.

---

## Builtins globais

```ps
post(...)            # imprime (join dos argumentos com espaço) e guarda no output
input(prompt)        # devolve str, ou Null no fim do stdin; o prompt é só posicional

open(path, mode="r", encoding="utf-8")     # -> PoolFile: .read() .readline() .readlines() .write(t)->int .close()
                                           #    .path() .bytes() .copy(d) .move(d) .delete() .save(p) | campos: .name .ext .size
len(x)  range(...)  type(x)
str(x)  int(x)  flo(x)  bool(x)   # conversores

id(x)  hex(n)  bin(n)  oct(n)  ord(c)  chr(n)
abs(n)  round(n)  sum(lista)  min(...)  max(...)
sorted(lista)  reversed(lista)  enumerate(lista)  zip(a, b, ...)

addEnd(l, v)  removeEnd(l)  addStart(l, v)  removeStart(l)
map(lista, fn)  filter(lista, fn)   # atenção: lista vem PRIMEIRO, depois a função

sleep(segundos)      # pausa a execução; no principal, as tarefas async andam enquanto isso
gather(...)          # agrega múltiplos futures
```

---

## Métodos

Chamados com ponto. Estão listados aqui inteiros porque não há como descobrir
quais existem lendo código — e "etc." não é documentação.

### Em qualquer valor

Nenhum. O nome do tipo é o builtin `type(x)`; o método `.type()`, que todo
valor tinha, saiu no 18.0.0.

### String

Tudo trabalha em **caractere**, não em byte: `"ção".len()` é 3, e
`"ção"[0]` não parte o UTF-8 no meio.

**Caixa** — pela tabela do Unicode, de qualquer escrita (`ç`, `ș`, `ạ`, `Ω`,
`ա`); um caractere pode virar dois (`"ß".upper()` é `"SS"`, `"ﬁ".upper()` é
`"FI"`). As classes do `is…` também: `"漢".isalpha()` é True.

| | |
|---|---|
| `.upper()` `.lower()` | caixa alta / baixa |
| `.title()` | primeira letra de cada palavra; dígito quebra palavra, então `"a1b".title()` é `"A1B"` |
| `.capitalize()` | só a primeira letra do texto |
| `.swapcase()` | inverte a caixa de cada letra |
| `.casefold()` | dobra mais que `.lower()` para comparação: `"ß".lower()` é `"ß"`, `"ß".casefold()` é `"ss"` |

**Aparar** — o argumento é um **conjunto de caracteres**, não um prefixo:
`"xyx".strip("xy")` come qualquer um dos dois, em qualquer ordem.

| | |
|---|---|
| `.strip(chars?)` `.lstrip(chars?)` `.rstrip(chars?)` | sem argumento, apara branco |

**Buscar** — `find` devolve `-1` quando não acha; `index` levanta erro.

| | |
|---|---|
| `.startswith(p)` `.endswith(s)` | bool |
| `.contains(sub)` `.has(sub)` | bool — grafias equivalentes |
| `.find(sub)` `.rfind(sub)` | posição, ou `-1` |
| `.index(sub)` `.rindex(sub)` | posição, ou **erro** |
| `.count(sub)` | ocorrências sem sobreposição |
| `.len()` | caracteres |

**Testar conteúdo** — em string vazia dão `False`, menos `isascii()` e
`isprintable()`, que dão `True` (a string vazia não tem caractere fora do ASCII
nem caractere não-imprimível). `isupper`/`islower`/`istitle` exigem pelo menos
uma letra com caixa.

| | |
|---|---|
| `.isalpha()` `.isdigit()` `.isnumeric()` `.isdecimal()` `.isalnum()` | |
| `.isspace()` `.isupper()` `.islower()` `.isascii()` `.istitle()` `.isprintable()` | |

**Quebrar e juntar** — `split()` sem separador quebra em qualquer corrida de
branco e descarta as pontas vazias; **com** separador, cada ocorrência gera um
campo, inclusive vazio. São regras diferentes.

| | |
|---|---|
| `.split(sep?, max?)` `.rsplit(...)` | lista |
| `.splitlines()` | `\r\n` conta como uma quebra só |
| `.join(lista)` | o alvo é o separador: `"-".join(["a","b"])` |
| `.replace(velho, novo, quantas?)` | alvo vazio casa em toda fronteira: `"a".replace("","x")` é `"xax"`; `velho` em lista troca todos por `novo`, ou em paralelo com `novo` lista: `"ab".replace(["a","b"], ["b","a"])` é `"ba"` |

**Partir e cortar borda** — `partition` devolve sempre 3 partes.

| | |
|---|---|
| `.partition(sep)` `.rpartition(sep)` | `(antes, sep, depois)`; sem o separador o texto vai pra frente no `partition` e pro fim no `rpartition` |
| `.removeprefix(p)` `.removesuffix(s)` | devolve intacto se não bate |

**Preencher** — largura em caractere.

| | |
|---|---|
| `.ljust(n, ch?)` `.rjust(n, ch?)` | |
| `.center(n, ch?)` | sobra ímpar vai pra **esquerda** quando largura e folga são ambas ímpares — `"ab".center(5)` é `"  ab "` |
| `.zfill(n)` | zeros **depois** do sinal: `"-5".zfill(4)` é `"-005"` |
| `.expandtabs(n=8)` | TAB vira espaço até a próxima parada |

**Regex** — a sintaxe é a do `re` do Python; ver [regex](regex/regex.md).

| | |
|---|---|
| `.match(padrao)` | bool, casando a string **inteira** |
| `.findall(padrao)` | lista |
| `.sub(padrao, troca)` | `\1`..`\99`, `\g<nome>` e `\g<0>` na troca viram os grupos (a regra do [`regex.sub`](regex/sub/sub.md)) |

**Número recebe método de string** por conversão automática: `(150).isdigit()`
vale sem `str()` na frente. `len` fica de fora (não significa nada em número),
e `bool` também.

### Lista

Alteram a lista **no lugar**, exceto `copy`.

| | |
|---|---|
| `.append(v)` `.extend(l)` `.insert(i, v)` | posição fora do fim gruda no fim |
| `.pop(i?)` | do fim sem argumento; erro se vazia |
| `.remove(v)` `.index(v)` | erro se não achar |
| `.count(v)` `.len()` | |
| `.reverse()` `.sort()` | `sort` é estável |
| `.clear()` `.copy()` | |

### Arquivo

O que `open()` devolve. Fechar é responsabilidade de quem abriu — ou do
[`using`](#using), que fecha mesmo se o bloco estourar.

| | |
|---|---|
| `.read(n?)` | tudo, ou no máximo `n` bytes |
| `.readline()` | uma linha, **com** a quebra no fim |
| `.readlines()` | lista de linhas, cada uma com a quebra |
| `.write(t)` | devolve quantos bytes escreveu; não-string vira texto |
| `.writelines(l)` | escreve cada item, sem inserir quebra |
| `.close()` | chamar duas vezes não é erro |

### Dicionário

`keys`/`values`/`items` saem em **ordem de inserção**.

| | |
|---|---|
| `.keys()` `.values()` `.items()` | listas; `items` dá tuplas |
| `.get(k, padrao?)` | `Null` se ausente, nunca erro |
| `.has(k)` `.contains(k)` | bool |
| `.pop(k, padrao?)` | sem padrão, chave ausente é **erro** |
| `.update(outro)` `.clear()` `.copy()` `.len()` | |

---

## Erros nomeados

Os erros de runtime da Jinga têm um `code` estável — é o nome que o
`catch (Tipo nome)` filtra:

| `code` | Quando ocorre |
|---|---|
| `AttributedValueError` | Valor incompatível atribuído a variável tipada (ex.: `str x = 10`) |
| `TypeError` | Tipo errado: operação entre tipos incompatíveis, aridade errada, RHS não-iterável em unpacking |
| `ValueError` | Tipo certo, valor que não serve: `int("abc")`, `max([])`, item ausente na lista, aridade errada em unpacking |
| `NameError` | Nome que não existe no escopo (`post(x)`) |
| `AttributeError` | Membro que o objeto não tem (`"abc".m`, `json.naoexiste`, `f.result`) |
| `OverflowError` | Número que não cabe no destino (`int(flo("inf"))`) |
| `ZeroDivisionError` | Divisão ou resto por zero |
| `IndexError` | Índice fora do intervalo, ao ler OU escrever |
| `KeyError` | Chave que não existe no dict |
| `ConversionError` | `char c = -1` — inteiro que não é um codepoint válido |
| `NotImplementedError` | módulo importado que não compila por motivo que não é sintaxe; limite do motor |
| `KeyError` / `IndexError` / `TimeoutError` / `NetworkError` / `IOError` / etc. | Erro de chave, índice, tempo esgotado, rede e I/O |

`raise Tipo` sem mensagem também funciona; a mensagem sai explicando o que faltou
(`IndexError: IndexError levantado sem mensagem; passe o motivo: raise IndexError('...')`),
para o traceback não ficar só com linha e coluna.

`catch (e)` sem tipo pega **qualquer** erro de runtime, independente da causa.

---