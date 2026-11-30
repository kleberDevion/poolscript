# Plano — tokens com símbolos e tabelas únicas

Ramo: `obra/tokens-tipados` (criado de `main` em `fdbd59bc`).
Estado: **fases 1 e 2 concluídas; fase 3 quase fechada (o parser compila, faltam
os `strcmp` de KW/OP e três listas).** Checkpoint em
`notas/ESTADO-TOKENS-SIMBOLOS.md` (2026-11-29).

Objetivo: o lexer/parser deixam de representar palavra-chave e operador como
texto solto comparado com literal de C. O token passa a carregar um símbolo
numérico (`PSSym`), produzido por uma tabela única, e o parser compara símbolo
com símbolo. As listas de palavras-chave, operadores e builtins passam a ter
uma fonte só, no formato `.def` que o projeto já usa em `ps_opcodes.def` e
`ps_tipos.def`.

O contrato externo (`--tokens`, `--ast`, `--bytecode`, `--metadata`, mensagens,
teste diferencial) não muda.

---

## 1. O que existe hoje

### 1.1. Representação do token

`vm/ps_lexer.h:14` — `PSTokType` é uma **categoria grossa**:

```
T_KW, T_IDENT, T_IDENT_UPPER, T_INT, T_FLO, T_STR, T_FSTRING, T_BOOL,
T_NULL, T_COLOR, T_OP, T_NEWLINE, T_INDENT, T_DEDENT, T_LPAREN, ... T_SINC
```

`vm/ps_lexer.h:41` — `PSToken`:

```
PSTokType type;
int32_t   line, col;
int64_t   i;
double    d;
char     *texto;      /* dono da memória; NULL quando não se aplica */
int32_t   texto_len;
int32_t   nchars;
int32_t   linha_fim, col_fim;
```

Não existe campo de símbolo. Para saber **qual** palavra-chave ou operador é,
o consumidor lê `texto` e compara com `strcmp`. A categoria `T_KW` vale para 64
palavras diferentes; `T_OP` vale para 35 grafias diferentes.

### 1.2. Tabelas de texto no lexer

| Tabela | Arquivo:linha | Conteúdo | Quem consome |
|---|---|---|---|
| `KEYWORDS[]` | `vm/ps_lexer.c:28` | 64 palavras | `le_ident` (`:1327`), `ps_lexer_keywords()` (`:68`), `--metadata` |
| `CORES[]` | `vm/ps_lexer.c:73` | 15 nomes | `le_cor` (`:1355`) |
| `MULTI_OPS[]` | `vm/ps_lexer.c:79` | 19 operadores | `le_operador` (`:1435`) |
| `SINGLE_OPS` | `vm/ps_lexer.c:88` | 16 caracteres (3 deles caem antes em `le_punct`) | `le_operador` (`:1445`) |
| literais `True`/`False`/`Null` | `vm/ps_lexer.c:1321-1325` | 3 grafias | `le_ident`, por `strncmp` |

`esta_na_lista` (`vm/ps_lexer.c:253`) faz `strlen` + `strncmp` linear. Todo
token textual recebe cópia própria em `guarda_texto` (`:402`): no modo fluxo,
num bloco de `TextoPedaco`; na lista inteira, num `malloc` por token. Isso vale
também para palavra-chave, operador e pontuação, cujo texto é sempre o mesmo.

### 1.3. Comparações no parser

`vm/ps_parser.c` tem **113 `strcmp`**, **3 `strncmp`** e **347 usos de
`texto`**. As portas de entrada de palavra-chave/operador são todas por texto:

| Função | Arquivo:linha | Chamadas | Forma |
|---|---|---|---|
| `checa_kw(p, "x")` | `:301` | 49 | `strcmp(t->texto, kw)` |
| `aceita_kw(p, "x")` | `:688` | 17 | consome se casar |
| `checa_op(p, "x")` | `:307` | 24 | `strcmp(t->texto, op)` |
| `checa_op_em(p, off, "x")` | `:636` | 4 | olha à frente |
| `op_eh(t, "x")` | `:2013` | 11 | `strcmp(t->texto, s)` |

Além delas, comparações diretas em `eh_op_atribuicao` (`:137`),
`eh_contextual_reservada` (`:143`), `eh_kw_funct` (`:315`),
`eh_grafia_morta` (`:327`), `eh_mod_funct` (`:339`), `kw_abre_expr` (`:950`),
`pode_iniciar_expr` (`:965`), `eh_tipo_count` (`:989`), `NAO_VALOR` (`:1652`),
`eh_tipo_kw_decl` (`:3612`), `eh_palavra_de_clausula` (`:3647`),
`recusa_clausula_solta` (`:3656`), `potencia` (`:1970`), `lado_tipo_do_is`
(`:2089`), entre outras.

### 1.4. Listas duplicadas no parser

| Lista | Arquivo:linha | Tamanho | Observação |
|---|---|---|---|
| `MODS_DE_POSICAO` | `:337` | 3 | `static`, `nonnull`, `NonNull` |
| `kw_abre_expr`/`NOMES` | `:952` | 35 | inclui nomes que **não são** `T_KW` (`upper`, `lower`, `create`, ...) e por isso são inalcançáveis nessa função; inclui builtins |
| `NAO_VALOR` | `:1652` | 24 | subconjunto de `KEYWORDS` |
| `TIPOS` (local do `to`) | `:1564` | 11 | inclui `float`, que **não** está em `ps_tipos.def` |
| `CLAUSULAS` | `:3649` | 6 | subconjunto de `KEYWORDS` |

### 1.5. Listas duplicadas fora do parser

| Lista | Arquivo:linha | Observação |
|---|---|---|
| `BUILTINS[]` | `vm/jinga_vm.c:25059` | 40 builtins; `nome` é texto; `fn` é ponteiro; `params` é texto |
| `B[]` (`tp_basico`) | `vm/ps_compiler.c:4022` | 9 nomes de tipo |
| `LOGICOS[]` (`tp_op`) | `vm/ps_compiler.c:4041` | 11 operadores lógicos/relacionais |
| `NOME_LIT[]` | `vm/ps_compiler.c:6418` | 8 nomes de tipo por `PSLitKind` |
| `KEYWORDS` (doc) | `docs/linguagem/01-estrutura-lexica.md:216` | lista escrita à mão |
| `KW` (gramática) | `docs/linguagem/gramatica.md:91` | lista escrita à mão; diz “as 64 palavras” |
| `OP` (gramática) | `docs/linguagem/gramatica.md:95` | lista escrita à mão |

O `--metadata` publica `keywords` a partir de `ps_lexer_keywords()` e
`builtins` a partir de `BUILTINS[]` (`vm/jinga_vm.c:32777` e `:32708`). O
editor (VS Code e Neovim) consome o metadata, não tem lista própria. Isso é
bom: a fonte única já é o caminho do editor.

### 1.6. Consumidores e contratos

- `--tokens` (`vm/main.c:1201`): imprime `{"t": ps_tok_nome(type), "v": texto}`.
  `t` e `v` são contrato do editor e dos testes (`teste/cli_roda.pr:478`).
- `--ast` e teste diferencial: o operador de `N_BINARY_OP`/`N_UNARY_OP` viaja
  em `PSNode.texto`, copiado por `dup_tok` (`vm/ps_parser.c:155`). A
  serialização compara texto, não símbolo.
- `--metadata`: `keywords`, `builtins`, `tipos_declaraveis`, `tipos_nomes`,
  `tipos_apelidos`.
- `make check` inclui `confere_metadata`, `gera_realce --portao`,
  `confere_gramatica`, teste diferencial (JIT e sem JIT), `make oom`.
- `PSToken` não é serializado nem exposto em arquivo; mudar o layout é seguro
  para o ABI do processo.

### 1.7. Achados da auditoria

1. `POST`, `PUT`, `DELETE` estão em `KEYWORDS` e **não são usados** pelo parser
   nem pelo compilador. São métodos HTTP que as libs `request`/`jinker` usam
   como **texto** (`request.post`, `methods=["POST"]`, `@app.post`), não
   construções da linguagem. `GET` e `PUSH`, ao contrário, são palavras reais
   (sintaxe de import). Decisão do dono: remover as três de `KEYWORDS`.
2. `object` está em `KEYWORDS` e é apelido de `Object` em `ps_tipos.def`. A doc
   diz que apelido vale por posição; reservar `object` contradiz isso
   (`object = 1` hoje é erro). Decisão do dono: apelidos saem; `object` deixa
   de ser tipo e, por consequência, deixa de ser palavra reservada.
3. `type` está em `KEYWORDS`, é builtin, mas o parser não o trata como
   palavra-chave; só o compilador o menciona. Decisão do dono: continua
   palavra reservada.
4. `to float` é aceito pela lista local do parser (`:1564`), mas `float` não é
   tipo em `ps_tipos.def`; `to flo` (o nome documentado) não é aceito pela
   lista local. Decisão do dono: o nome canônico passa a ser `float`; `flo`
   sai, sem apelido.
5. `kw_abre_expr` mistura palavra-chave, builtin e método de string. Só a
   parte `T_KW` é alcançável; o resto é peso morto e esconde a regra real.
6. `NAO_VALOR` e `CLAUSULAS` repetem subconjuntos de `KEYWORDS` e podem
   divergir em silêncio (já divergiram em outros pontos do projeto).
7. O texto de palavra-chave/operador/pontuação é copiado por token sem
   necessidade: é sempre a mesma string.
8. `CORES` é uma lista de valores, não de símbolos da linguagem; pode entrar
   na mesma tabela com categoria própria, mas não precisa virar `T_KW`.

---

## 2. Desenho proposto

### 2.1. Tabela única de símbolos fixos: `vm/ps_simbolos.def`

Formato X-macro, como `ps_opcodes.def` e `ps_tipos.def`:

```
/*
 * Símbolos fixos da linguagem — UMA tabela.
 * PS_SIMBOLO(SUFIXO, "grafia", CATEGORIA, FLAGS)
 *   CATEGORIA: PS_CAT_KW | PS_CAT_OP | PS_CAT_PUNCT | PS_CAT_BOOL | PS_CAT_NULL | PS_CAT_COR
 *   FLAGS: PS_F_ABRE_EXPR | PS_F_NAO_VALOR | PS_F_CLAUSULA | PS_F_MOD |
 *          PS_F_TIPO | PS_F_BUILTIN | PS_F_HISTORICO
 */
PS_SIMBOLO(IF,        "if",       PS_CAT_KW,    PS_F_NAO_VALOR)
PS_SIMBOLO(ELSE,      "else",     PS_CAT_KW,    PS_F_NAO_VALOR | PS_F_CLAUSULA)
...
PS_SIMBOLO(FUNCT,     "funct",    PS_CAT_KW,    PS_F_NAO_VALOR | PS_F_ABRE_EXPR)
...
PS_SIMBOLO(EQ,        "=",        PS_CAT_OP,    0)
PS_SIMBOLO(PLUS_EQ,   "+=",       PS_CAT_OP,    PS_F_ATRIBUICAO)
PS_SIMBOLO(LPAREN,    "(",        PS_CAT_PUNCT, 0)
...
PS_SIMBOLO(TRUE,      "True",     PS_CAT_BOOL,  0)
PS_SIMBOLO(FALSE,     "False",    PS_CAT_BOOL,  0)
PS_SIMBOLO(NULL,      "Null",     PS_CAT_NULL,  0)
```

`vm/ps_simbolos.h` gera:

```
typedef enum {
    PS_SYM_NONE = 0,
#define PS_SIMBOLO(suf, grafia, cat, flags) PS_SYM_##suf,
#include "ps_simbolos.def"
#undef PS_SIMBOLO
    PS_SYM__N
} PSSym;

typedef struct {
    const char *grafia;
    uint8_t     cat;
    uint16_t    flags;
} PSSimbolo;
```

Funções (implementadas em `ps_lexer.c` ou num `ps_simbolos.c` novo, sem
dependência da VM):

```
PSSym       ps_simbolo_por_texto(const char *s, int n);  /* 0 = nenhum */
const char *ps_simbolo_grafia(PSSym s);
const PSSimbolo *ps_simbolo_info(PSSym s);
int         ps_simbolo_tem(PSSym s, unsigned flag);
int         ps_simbolo_eh_keyword(PSSym s);
int         ps_simbolo_eh_operador(PSSym s);
```

A busca continua linear com `len` + `memcmp`, igual a `esta_na_lista`, mas
devolvendo o símbolo. Se a lista crescer, cabe um índice por primeira letra;
não é necessário agora.

`ps_lexer_keywords()` passa a montar (uma vez) a lista de grafias com
`cat == PS_CAT_KW`, em vez de manter `KEYWORDS[]`. `--metadata` não muda.

### 2.2. `PSToken` com símbolo

```
typedef struct {
    PSTokType type;     /* categoria (T_KW, T_OP, T_IDENT, ...) */
    PSSym     sym;      /* símbolo fixo; PS_SYM_NONE em nome/literal */
    int32_t   line, col;
    int64_t   i;
    double    d;
    const char *texto;  /* nome/literal: dono é o bloco; símbolo: estático */
    int32_t   texto_len;
    ...
} PSToken;
```

Regra de preenchimento:

- `T_KW`/`T_OP`/pontuação/`T_BOOL`/`T_NULL`/`T_COLOR`: `sym` preenchido e
  `texto` aponta para `ps_simbolo_grafia(sym)` (estático, sem `malloc`).
- `T_IDENT`/`T_IDENT_UPPER`/`T_INT`/`T_FLO`/`T_STR`/`T_FSTRING`/`T_BYTES`/
  `T_ERRO`: `sym = PS_SYM_NONE`, `texto` como hoje, dono é o bloco.
- `T_NEWLINE`/`T_INDENT`/`T_DEDENT`/`T_SINC`/`T_EOF`: `sym = PS_SYM_NONE`,
  `texto = NULL`.

`texto_len` continua valendo para todos. `ps_tok_nome` não muda. `--tokens`
continua imprimindo exatamente a mesma grafia.

### 2.3. Parser por símbolo

Novas portas de entrada:

```
static int checa_sim(P *p, PSSym s);
static int aceita_sim(P *p, PSSym s);
static int checa_sim_em(P *p, int off, PSSym s);
static int op_eh(PSToken *t, PSSym s);
```

Substituições mecânicas:

- `checa_kw(p, "if")` → `checa_sim(p, PS_SYM_IF)` (49 chamadas).
- `aceita_kw(p, "in")` → `aceita_sim(p, PS_SYM_IN)` (17 chamadas).
- `checa_op(p, "=")` → `checa_sim(p, PS_SYM_EQ)` (24 chamadas).
- `checa_op_em(p, 1, "|")` → `checa_sim_em(p, 1, PS_SYM_PIPE)` (4 chamadas).
- `op_eh(t, "*")` → `op_eh(t, PS_SYM_STAR)` (11 chamadas).
- `eh_op_atribuicao(op)` → `ps_simbolo_tem(op->sym, PS_F_ATRIBUICAO)`.
- `eh_mod_funct`/`MODS_DE_POSICAO` → flag `PS_F_MOD` na tabela.
- `kw_abre_expr` → `ps_simbolo_tem(t->sym, PS_F_ABRE_EXPR)`; a lista de 35
  nomes morre.
- `NAO_VALOR` → `ps_simbolo_tem(t->sym, PS_F_NAO_VALOR)`.
- `eh_palavra_de_clausula`/`CLAUSULAS` → `ps_simbolo_tem(t->sym, PS_F_CLAUSULA)`.
- `TIPOS` local do `to` → `ps_tipo_info(tt->texto)` (com a decisão sobre
  `float` em §5).
- `eh_grafia_morta`/`action`/`reaction` → mantém texto (não são símbolos) ou
  vira flag `PS_F_HISTORICO` com mensagem própria.

O que **não** muda: `t->texto` continua sendo usado em mensagens de erro e
`dup_tok` continua copiando para a arena. Para símbolo fixo, `dup_tok` pode
devolver `ps_simbolo_grafia(t->sym)` direto (ponteiro estático) e economizar
arena; é otimização opcional, com o mesmo texto na AST.

### 2.4. Builtins: `vm/ps_builtins.def`

O `BUILTINS[]` já é uma struct, mas o nome ainda é texto e a lista vive dentro
de `jinga_vm.c`. A proposta é a mesma forma de `ps_opcodes.def`:

```
PS_BUILTIN(ASSERT, "assert", nativa_assert, "cond,esperado=Null,mensagem=Null")
PS_BUILTIN(POST,   "post",   nativa_post,   NULL)
...
```

- Em `jinga_vm.c`: gera `Builtin BUILTINS[]`, `enum PSBuiltin`, `NBUILTINS`,
  sem mudar a ordem atual (o índice `as.nativa` é atribuído em partida pela
  mesma tabela; não há bytecode persistido).
- Em `ps_builtins.h`: gera o enum e `ps_builtin_info(const char *nome)` /
  `ps_builtin_nome(PSBuiltin b)` para parser/compilador/metadata.
- `--metadata` continua publicando a mesma lista.
- `retornos_medidos.inc` e `aridades_medidas.inc` continuam por nome; o portão
  `mede_aridades --confere` já confere a tabela medida contra o motor.

Nesta frente o ganho é a fonte única. Trocar todas as comparações de nome de
builtin no compilador/VM por enum é fase separada (§4, fase 5), porque há
nomes que não são builtin de topo (métodos de `str`, módulos, `dataentity`).

### 2.5. AST e compilador (fase separada)

Hoje `N_BINARY_OP.texto`/`N_UNARY_OP.texto` guardam o operador como texto e o
compilador compara com `strcmp` (`ps_compiler.c:6443`, `:6499`, `:6504`,
`:6521`, ...). Proposta opcional:

- `PSNode` ganha `uint16_t op` (ou reaproveita `i2`), preenchido pelo parser a
  partir de `PSSym`.
- O compilador troca a cadeia de `strcmp` por `switch (n->op)`.
- `texto` continua preenchido com a grafia canônica, porque `--ast` e o teste
  diferencial comparam texto.
- `PSNode` é interno; não há serialização binária persistida.

Isso reduz a maior parte dos 251 `strcmp` do compilador, mas é uma mudança
maior e independente do token. Fica para depois de o front-end estar verde.

---

## 3. Fases

### Fase 0 — Baseline e contrato

- Guardar `--metadata`, `--tokens`, `--ast` e `--bytecode` de um corpus
  (exemplos da doc, `teste/*.pr`, casos da suíte) antes de mexer.
- Sem código de produção.

Saída: arquivos de ouro para comparação.

### Fase 1 — `ps_simbolos.def` + `ps_simbolos.h` (concluída)

- Criar a tabela com todas as grafias atuais de `KEYWORDS`, `MULTI_OPS`,
  `SINGLE_OPS`, `True/False/Null` e `CORES`.
- Criar enum, struct e funções de consulta.
- `ps_lexer_keywords()` passa a derivar da tabela.
- Nenhum consumidor muda ainda.

Saída: `ps_lexer.c` compila; `--metadata.keywords` idêntico ao baseline.

### Fase 2 — Lexer emite `sym` (concluída)

- `PSToken` ganha `PSSym sym`.
- `novo_token` zera `sym`.
- `le_ident`, `le_operador`, `le_punct`, `le_cor` usam a tabela.
- Para símbolo fixo, `texto` aponta para a grafia estática e não chama
  `guarda_texto`.
- Remover `KEYWORDS`, `CORES`, `MULTI_OPS`, `SINGLE_OPS` e `esta_na_lista`
  (ou manter só como view gerada, se algum consumidor precisar).
- `ps_tok_nome` e `--tokens` inalterados.

Saída: `--tokens` idêntico ao baseline em todo o corpus; `make oom` sem
regressão.

### Fase 3 — Parser por símbolo (em andamento)

- Trocar as 5 portas de entrada e as comparações diretas listadas em §1.3.
- Eliminar as listas duplicadas de §1.4.
- `kw_abre_expr`, `NAO_VALOR`, `CLAUSULAS`, `MODS_DE_POSICAO` viram flags.
- `dup_tok` pode usar a grafia estática para símbolo.

Saída: `ps_parser.c` sem `strcmp` de palavra-chave/operador; só restam
comparações de nome, tipo, membro e mensagem. `--ast` e `--bytecode` idênticos
ao baseline; teste diferencial verde.

Estado em 2026-11-29: as 5 portas de entrada e `op_eh` já são por símbolo;
`MODS_DE_POSICAO`, `kw_abre_expr` e `eh_op_atribuicao` já são flag/símbolo.
Faltam os `strcmp` de KW/OP e as listas `NAO_VALOR`, `CLAUSULAS` e `TIPOS`.
Detalhe em `notas/ESTADO-TOKENS-SIMBOLOS.md`.

### Fase 4 — Builtins em `.def`

- Criar `ps_builtins.def` + `ps_builtins.h`.
- `jinga_vm.c` gera `BUILTINS[]` e o enum.
- Parser/compilador passam a ter `ps_builtin_info` disponível.
- `--metadata.builtins` idêntico.

Saída: `BUILTINS[]` não é mais escrito à mão; `mede_aridades --confere` verde.

### Fase 5 — Operador na AST/compilador (opcional)

- `PSNode.op` e `switch` no compilador.
- Só entra se as fases 1–4 estiverem verdes e o dono aprovar o escopo.

### Fase 6 — Migração de tipos e docs

- Aplicar §5: remover `POST`/`PUT`/`DELETE`; remover os 12 apelidos; `flo` →
  `float`; `flo()` → `float()`; `type` fica; `json`/`JSON`/`object` viram
  identificadores.
- Atualizar `ps_tipos.def`, `KEYWORDS`/`ps_simbolos.def`, strings da VM,
  `--metadata`, docs, testes, exemplos e scripts.
- Atualizar `docs/linguagem/01-estrutura-lexica.md` §1.5/§1.7/§1.8 e
  `docs/linguagem/gramatica.md` §KW/§OP para apontar a tabela como fonte.
  Se possível, gerar as linhas `KW :=`/`OP :=` do `--metadata`, como já se faz
  com o realce.
- Rodar os portões de §5.2 com ouro novo.

---

## 4. Contratos que não podem mudar

1. `--tokens`: `t` = `ps_tok_nome(type)`, `v` = grafia exata, `l/c/n/l2/c2`.
2. `--metadata.keywords` e `--metadata.builtins`: mesmos nomes e ordem atual.
3. `--ast` e `--bytecode`: mesma serialização; operador continua saindo como
   texto canônico.
4. Mensagens de erro: continuam citando a grafia (`'if'`, `'+='`).
5. `ps_lexer_keywords`, `ps_parser_tipos_decl`, `ps_parser_mods_de_posicao`:
   mesma assinatura e mesmo conteúdo.
6. Modo fluxo/OOM: token de símbolo não pode falhar por falta de memória (o
   texto é estático); nome/literal continua com a regra atual de desfazer o
   token.
7. Teste diferencial com JIT e sem JIT.

---

## 5. Decisões do dono (2026-11-27)

Todas confirmadas. Nada aqui é pergunta em aberto.

1. **`POST`/`PUT`/`DELETE`**: saem de `KEYWORDS` e do parser. São verbos HTTP
   usados como **texto** pelas libs (`request.post`, `jinker`
   `methods=["POST"]`, `@app.post`); não são sintaxe. `GET`/`PUSH` ficam
   (import). Efeito: as três grafias viram identificadores válidos.
2. **Apelidos de tipo**: saem todos. `ps_tipos.def` perde as 12 linhas
   `PS_APELIDO`: `string`, `String`, `integer`, `Integer`, `tuple`, `Tuple`,
   `dictionary`, `Dictionary`, `json`, `JSON`, `object`, `Long`. A máquina de
   apelidos (`ps_tipos.h`, `--metadata.tipos_apelidos`) fica vazia ou sai.
3. **`flo` → `float`**: o tipo canônico passa a ser `float`; `flo` sai, sem
   apelido. `float` vira palavra reservada (como `int`, `str`, `bool`).
   `to float` passa a ser a única forma; `to flo` vira erro.
4. **Builtin `flo()` → `float()`**: junto de (3); `flo(` deixa de existir.
5. **`type`**: continua palavra reservada (e builtin `type(x)`).
6. **`json`/`JSON`/`object`**: saem de `KEYWORDS`, viram identificadores.
   `json` continua funcionando como **módulo** (`import json`, `json.parse`),
   agora como `T_IDENT`. `JSON` deixa de ser tipo; `object` deixa de ser
   reservada.
7. **Ordem**: primeiro as fases 1–4 (tokens) com o vocabulário **atual**,
   para o refactor ficar verde e reversível; depois a fase 6 aplica 1–6 num
   commit de migração próprio. A fase 5 (AST/compilador) só depois, se
   aprovada.

### 5.1. Impacto da migração `flo` → `float`

Contagem por palavra exata (`grep -wo`), antes da migração:

| Área | `flo` | `float` | `flo(` |
|---|---:|---:|---:|
| `vm/` | 255 | — | — |
| `docs/` | 208 | 11 | — |
| `teste/` | 282 | 22 | — |
| `scripts/` | 84 | 0 | — |
| `examples/` | 2 | 0 | — |
| **total** | **831** | **33** | **107** |

- Em `vm/`, **não** fazer substituição cega: `T_FLO`, `V_FLOAT`, `aceita_flo`,
  `nativa_flo`, `PS_TIPO(FLO, ...)`, variáveis locais `flo` são nomes internos
  de C e ficam. Mudam só as **strings voltadas à linguagem** (28 literais
  `"flo"`), mensagens e a linha `PS_TIPO(FLO, "float", ...)`.
- Em `docs/`, `teste/`, `examples/`, `scripts/`, `flo` é sempre palavra
  reservada (não existe variável `flo` em código válido), então a substituição
  por palavra inteira é segura para o código; conferir strings/comentários que
  falem de `flo` como dado.
- `float` hoje não é reservada: 33 usos em `docs/`/`teste/` podem ser
  identificadores. Auditar antes; se algum for variável, renomear.
- `--metadata.tipos_nomes` passa a publicar `float`; `tipos_apelidos` fica
  vazio. `type(1.0)` passa a devolver `"float"`. `--tokens` de `flo` deixa de
  existir; `float` vira `T_KW`.
- O nome C `T_FLO`/`V_FLOAT` pode ficar; é interno. Se o dono quiser simetria,
  renomear `T_FLO` → `T_FLOAT` é um segundo passo mecânico, sem efeito externo.

### 5.2. Portões que precisam de ouro novo na fase 6

- `teste/confere_metadata.pr` (keywords e apelidos mudam).
- `scripts/gera_realce.pr --portao` (realce deriva do metadata).
- `teste/cli_roda.pr` (`--tokens` de `flo`/`float`).
- Testes de `type()` e mensagens que citam `flo`.
- Docs: `docs/linguagem/01-estrutura-lexica.md`,
  `docs/linguagem/gramatica.md` (listas KW/OP), e os guias que usam `flo`,
  apelidos, `POST`/`PUT`/`DELETE`.

---

## 6. Verificação

Ambiente normal (o do dono/codespace):

```
make pool
./testar
JINGA_JIT=0 ./testar
make unidade
./pool teste/confere_metadata.pr
./pool scripts/gera_realce.pr --portao
./pool scripts/confere_gramatica.pr
./pool scripts/confere_checador.pr
./pool scripts/confere_editor.pr
./pool scripts/confere_suite.pr
./pool scripts/mede_aridades.pr --confere
make oom
make check-asan        # se o ambiente permitir
```

Comparação de contrato (antes/depois, no corpus da fase 0):

```
./pool --metadata
./pool --tokens < caso.pr
./pool --ast < caso.pr
./pool --bytecode < caso.pr
```

Neste sandbox (Termux/proot) **não é possível linkar o `pool` completo**:
faltam cabeçalhos de `png`, `libpq` e `mongoc`, e o `proot` quebra o clang
quando ele abre `-cc1` em compilação de vários arquivos. O que dá para fazer
aqui, a cada fase:

```
gcc -c -O2 -Ivm vm/ps_lexer.c
gcc -c -O2 -Ivm vm/ps_parser.c
```

Compilação por arquivo funciona. A suíte completa fica para o ambiente do dono;
o plano não declara “pronto” sem ela.

---

## 7. Riscos e rollback

- **Texto do token**: qualquer divergência de grafia quebra `--tokens` e o
  editor. Mitigação: a tabela usa exatamente as strings atuais; comparação de
  ouro na fase 0.
- **AST/bytecode**: manter `PSNode.texto` canônico; não trocar por símbolo na
  serialização.
- **Modo fluxo**: `texto` estático não pertence ao bloco; conferir que ninguém
  libera `texto` de token (hoje o bloco libera os pedaços inteiros, não campo
  a campo).
- **OOM**: símbolo deixa de alocar; nome/literal continua igual. Rodar
  `make oom`.
- **Divergência de listas**: o desenho elimina as cópias; qualquer lista nova
  deve ser flag na tabela, não array local.
- **Rollback**: cada fase é um commit isolado no ramo `obra/tokens-tipados`.
  Reverter uma fase não exige reverter as outras, desde que a ordem seja
  respeitada.

---

## 8. Ordem de execução proposta

1. Fase 1 (tabela) — sem mudança de comportamento.
2. Fase 2 (lexer) — contrato `--tokens` conferido.
3. Fase 3 (parser) — contrato `--ast`/`--bytecode` conferido.
4. Fase 4 (builtins) — contrato `--metadata` conferido.
5. Fase 6 (migração de tipos/docs) — decisões §5, em commit próprio.
6. Fase 5 (AST/compilador) — só depois, se aprovada.

Cada fase: compilar, rodar o portão mínimo disponível, comparar o ouro, e só
então seguir.
