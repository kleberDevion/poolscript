# Medição dos apelidos de tipo (antes de remover — pedido em A-FAZER-TIPOS §1)

Medido em 2026-12-09, 20.0.52, sobre o `main` limpo (árvore sem alteração).

A tabela única é `vm/ps_tipos.def`; os apelidos são as linhas `PS_APELIDO`
(linhas 38–49) e o `--metadata` os publica em `tipos_apelidos` e em
`tipos_declaraveis`. Ninguém mais escreve lista de apelido à mão.

## Os apelidos que existem hoje

| apelido | de |
|---|---|
| `string`, `String` | `str` |
| `integer`, `Integer` | `int` |
| `tuple`, `Tuple` | `tup` |
| `dictionary`, `Dictionary` | `dict` |
| `json`, `JSON` | `dict` |
| `object` | `Object` |
| `Long` | `long` |

O pedido nomeia cinco: `String`, `Integer`, `Long`, `Dictionary`, `Object`.
Desses, **só `String`, `Integer` e `Long` são grafias que não existem como tipo
canônico** (`Dictionary` ≠ `dict`; e `Object` **é** o nome canônico, só
`object` é apelido — remover `Object` tira o tipo inteiro).

## Onde cada um aparece

Contei token a token no repositório. Coluna "decl" = posição de declaração de
verdade (`T nome =`, `T funct f(`, parâmetro, retorno). O resto é palavra solta
(count/average `is`, `for x in`, `__name__`, texto de comentário/string, JSON
`True/False`).

### O que a suíte testa como apelido (remover quebra estes casos)

| arquivo | caso | apelido exercitado |
|---|---|---|
| `teste/ClangFILES/casos_linguagem.c:2182` | "tipagem estatica: JSON e Long abrem declaracao" | `JSON`, `Long` |
| `teste/ClangFILES/casos_linguagem.c:2188` | "JSON vale em `is` e em `count`" | `JSON` |
| `teste/ClangFILES/casos_linguagem.c:2328` | declaração `Integer n = 7` | `Integer` |
| `teste/ClangFILES/casos_linguagem.c:2331` | declaração `Dictionary d = {"k": 1}` | `Dictionary` |
| `teste/ClangFILES/casos_linguagem.c:3432` | `funct f(String s, Integer n)` | `String`, `Integer` |
| `teste/ClangFILES/casos_diferencial.c:946` | `JSON j`, `Long y` | `JSON`, `Long` |
| `teste/ClangFILES/casos_diferencial.c:1012` | `string s`, `Integer n`, `tuple t`, `Dictionary d` | `string`, `Integer`, `tuple`, `Dictionary` |
| `teste/ClangFILES/casos_diferencial.c:1717` | `funct f(String s, Integer n)` | `String`, `Integer` |

Também `casos_linguagem.c:2184` (`Long y = 5`). São **9 casos** fixos que
dependem de apelido. Remover apelido **sem reescrever esses casos** é matar a
suíte: eles passam hoje e passariam a dar `NameError`/`SyntaxError`.

### Doc (a régua do P1)

- `md/JINGA-TUDO.md:316` — tabela de apelidos, inteira, a remover.
- `md/JINGA-TUDO.md:351` — exemplo `String apelido = "tambem str"` no bloco de
  declaration; sai ou vira `str`.
- `md/JINGA-TUDO.md:695` — cita `String` como nome declarável à direita de `is`.
- `md/JINGA-TUDO.md:275` — a lista de palavras reservadas e a frase "os
  apelidos de tipo valem só por posição".

### Exemplos

- `examples/tipos.pr:1,4,8,12,16,17` — a vitrine dos apelidos (`Long`, `Tuple`,
  `Integer`, `String`, `Dictionary`, `dictionary`). Este arquivo **existe** pra
  mostrar que o apelido funciona; removendo apelido, ele mostra o contrário ou
  quebra. Precisa decidir: reescrever com o canônico, ou apagar as linhas de
  apelido e manter só as canônicas.

## Conta por alias (posição de declaração, `teste/` + `docs/` + `examples/`)

| apelido | em `teste/` (casos .c) | em `docs/*.pr` | em `examples/*.pr` |
|---|---|---|---|
| `String` | 2 | 0 | 1 |
| `Integer` | 3 | 0 | 1 |
| `Long` | 1 | 0 | 1 |
| `Dictionary` | 1 | 0 | 1 |
| `dictionary` | 0 | 0 | 1 |
| `tuple` | 0 | 0 | 1 |
| `Tuple` | 0 | 0 | 1 |
| `JSON` | 2 | 0 | 0 |

Sobre largura bruta (todas as ocorrências, qualquer contexto):

- `String` 60, `Integer` 25, `Long` 18, `Dictionary` 20, `dictionary` 23,
  `tuple` 51, `Tuple` 15 — pequeno (dezenas), todo localizável.
- `Object` **596** — mas é o tipo canônico; não é apelido a remover. `object`
  (minúsculo) 374, boa parte como palavra/valor JSON.
- `json` 1004 / `JSON` 373 — mistura **módulo `json`** (import json,
  json.parse), texto JSON e o apelido de `dict`. Remover este apelido exige
  separar as três, o que é o maior trabalho desta lista e não está no pedido
  literal (o pedido não cita `json`).

## O que o pedido precisa decidir antes do código

1. **`Object` fica.** É o nome canônico do tipo aberto; "remover `Object`" só
   faz sentido como "remover `object`" (minúsculo). Confirmar.
2. **`json`/`JSON` não estão no pedido.** A nota não os lista; a tabela os tem
   como apelido de `dict`. Remover ou manter neste lote? Se mantiver, o lote
   mexe só em `string/String`, `integer/Integer`, `tuple/Tuple`,
   `dictionary/Dictionary`, `Long`.
3. **`tuple`/`Tuple`** também não estão no pedido literal (que cita
   `String, Integer, Long, Dictionary, Object`). Mesma pergunta.
4. **`examples/tipos.pr`** — reescrever com o canônico, ou deixar de ser a
   vitrine de apelidos?
5. Os **9 casos da suíte** que exercitam apelido: viram casos do canônico (o
   mesmo programa, com `str`/`int`/`dict`/`long`/`tup`/`JSON`) ou saem da
   suíte? Regra do `CLAUDE.md`: erro novo = teste novo; mas aqui não é defeito,
   é remoção de recurso — o caso que testava o apelido sai, e o canônico já tem
   cobertura própria.

## Ordem sugerida (um commit)

1. `vm/ps_tipos.def` — as linhas `PS_APELIDO` a sair.
2. `teste/ClangFILES/casos_*.c` — os 9 casos, reescritos pro canônico ou
   removidos.
3. `md/JINGA-TUDO.md` (316, 351, 695, 275) e `examples/tipos.pr`.
4. `make check` (P1 acusa doc que promete apelido).

---

# Medição dos decoradores `@static` / `@NonNull` (pedido §2)

Os dois **já têm** a forma colada equivalente e é ela que o código recomenda:

| decorador | forma colada (a que fica) | onde |
|---|---|---|
| `@NonNull` | `nonnull funct f(...)` | `vm/ps_ast.h:122-126`, `ps_compiler.c:9141` |
| `@static` | `static funct m(...)` | idem |

O compilador resolve os dois em compilação (`ps_compiler.c:7743`, "Três
decoradores são resolvidos em COMPILAÇÃO"), por `pendente_static` /
`pendente_nonnull`. Remover o decorador é remover esses dois caminhos de
pendência, **não** a `Proto.eh_static` / `eh_nonnull` (que continuam sendo o
efeito da forma colada).

## Casos que usam `@static` / `@NonNull` (vão quebrar se o decorador sair)

`teste/ClangFILES/casos_diferencial.c`: #138 (430), #338 (1030), #410 (1246),
#411 (1249), #413 (1255), #576 (1744), #656 (1984), #744 (2248), #881 (2659),
#997 (3007), #1011 (3049), #1030–#1032 (3106–3113), #1259/#1260 (3793/3796),
#1282/#1284 (3862/3868).  — **~19 casos**

`teste/ClangFILES/casos_linguagem.c`: 1021 (`@static` em método), 2373
(`@static` chamado pela instância), 2496 ("`@static` e `@NonNull` viraram
modificadores"), 2696 ("@static continua valendo"), 2700 ("@NonNull continua
valendo"), 2715 ("static nao vaza pra funct aninhada"). — **6 casos**

`teste/ClangFILES/casos_equivalencia.c`: 973 (`@static` x funct solta). — **1**

`teste/jingaFILES/programas.pr:420`, `teste/jingaFILES/equivalencia.pr:181`
(geradores usam os decoradores). — **2 geradores**

No total: **~26 casos + 2 geradores**. Vários deles existem EXATAMENTE pra
provar que o decorador "continua valendo" (linguagem.c:2496, 2696, 2700) — e
`casos_diferencial.c:1246` mede o decorador e a forma colada lado a lado.

## Decisão necessária antes do código

O pedido §2 (remover os decoradores) e o pedido §3 (static como valor
estático, C/C++) **já foram contraditos** pelo Kleber: "deixa a bosta do static
como ta, era pra ser assim". Então:

- `@static`: **fica** — é o que diz a decisão dele, e a forma colada continuam
  ambos.
- `@NonNull`: se sair, sai só ele, e todos os casos que o exercitam (≈6) viram
  casos de `nonnull funct` (efeito igual, sintaxe nova) — a suíte mede
  RESULTADO, então a reescrita só troca a cabeça.

Nenhuma dessas duas mudanças é feita sem o Kleber confirmar, porque as duas
discordam do que ele escreveu por último.

---

# FEITO (2026-12-09) — todos os apelidos removidos

Decisão dele, na hora: "não está no pedido mais é apelido. só faz". Saíram
**todos**, não só os cinco da nota: `string/String`, `integer/Integer`,
`tuple/Tuple`, `dictionary/Dictionary`, `json/JSON`, `object`, `Long`. A macro
`PS_APELIDO` continua em `ps_tipos.def` (os `.h`/parser/metadata a expandem),
sem nenhuma linha — a tabela de tipos agora tem só a grafia canônica.

## O que mudou

- `vm/ps_tipos.def` — as 12 linhas `PS_APELIDO` fora.
- `vm/ps_tipos.h` — `ps_tipo_info` só consulta o canônico; a lista de apelidos
  ficou com sentinela para não ser array de tamanho zero.
- `vm/ps_parser.c` e `vm/jinga_vm.c` — os laços pulam a sentinela; o
  `--metadata` publica `"tipos_apelidos": {}` (vazio).
- Suíte: 9 casos que exercitavam apelido foram reescritos pro canônico, e 4
  casos novos medem a remoção: `Long`/`Dictionary`/`string` como tipo dão
  `AttributedValueError: tipo X não existe`, `String` no parâmetro idem,
  `json` como tipo é `SyntaxError` (é KW, não abre declaração), e `Object`
  continua valendo. Os pares duplicados no `casos_diferencial.c` (#310/#311/
  #374/#567/#644…) foram corrigidos juntos.
- Doc: `md/JINGA-TUDO.md`, `docs/linguagem/01,02,03,04,06,07,14`,
  `docs/Jinga.md`, `docs/lsp.md` — a tabela de apelidos virou a frase "não há
  apelido", e os blocos de exemplo (`string`/`object`/`String` em declaração)
  passaram ao canônico. 7 blocos de doc foram os que o
  `audita_exemplos_doc` acusou, e passaram.
- `examples/tipos.pr` — só as grafias canônicas.
- `editor/nvim/syntax/jinga.vim` e `editor/vscode/syntaxes/jinga.tmLanguage.json`
  — regerados pelo `gera_realce.pr`, que agora **não emite** o `syn match` de
  apelidos quando a lista é vazia (antes saía `\<\%(\)\>`, que não casa nada).
  `scripts/gera_realce.pr` também deixou de comer a linha de comentário que
  vinha depois da marca.
- `editor/vscode/teste_servidor.js` — 3 casos de hover que dependiam de apelido
  (`String = str`, `json = dict`, `static String`/`object conn`) foram ao
  canônico; o hover de `str` continua dizendo `tipo primitivo`.

## Verificação

- `bin/testar` (com JIT): **10408 casos, 10408 passam**.
- `bin/testar` com `JINGA_JIT=0`: passou (log em `/tmp/jit0b.log`).
- `--metadata`: `tipos_apelidos` vazio; `tipos_declaraveis` só com canônicos.
- `gera_realce.pr --portao`, `audita_exemplos_doc.pr` (e `--portao`),
  `confere_editor.pr`, `teste_servidor.js` (LSP), `teste_nvim.sh`,
  `confere_cobertura_doc.pr`, `programas.pr`: todos verdes.
- Um comportamento que fica: `json`, `JSON` e `object` continuam **palavras
  reservadas** (`ps_simbolos.def`, `PS_CAT_KW`) — não abrem declaração, mas um
  `json d = ...` é `SyntaxError: dois comandos na mesma linha`, não
  `NameError`. É o pedido de hoje sem mexer no vocabulário.
