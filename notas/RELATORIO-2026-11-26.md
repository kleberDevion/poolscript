# Relatório — estado real do motor após a limpeza do C e a frente de símbolos

Data: 2026-11-26. Branch analisada: `main` (workspace). Este documento é só
medição e plano; nada aqui foi executado sem `make pool` + caso de fumaça.

---

## 1. O que foi medido agora

| Fato | Como foi medido |
|---|---|
| Compila | `make pool` → 0 erros, 0 warnings |
| `./pool --version` | responde; binário instalado em `/usr/local/bin/jinga` |
| `ps_c.c` / `ps_c.h` | **não existem** (nem no disco nem no git) |
| `N_C_*` / `ps_c_*` no código | `grep` → **0** em `ps_parser.c`, `ps_compiler.c`, `jinga_vm.c`, `editor/vscode/server.js` |
| Tabela de símbolo | **não existe**: `ps_lexer.h` não tem `PSToken.simbolo`, nem `ps_kw.def` |
| `PSTokType` | continua o único discriminador; 70 sítios em `ps_parser.c` comparam `->texto` |
| Casos da suíte | ~10.402 |
| Portões | `make check` = `./testar` + `JINGA_TESTE_JIT=0 ./testar` + `unidade` + `confere_metadata` + ... |

Suíte rodando em `/tmp/r1.log` (com JIT) e `/tmp/r2.log` (sem JIT). O número
de falhas que ela der é a régua deste relatório — as seções 3 e 4 não dependem
dele.

---

## 2. O que ficou PRONTO da remoção do C

Isto é bom e deve ser mantido:

- `Makefile` sem `ps_c.o`; nenhum `#include "ps_c.h"`.
- Parser sem `typedef`, `struct`, `union`, `enum` do C, sem `include`, sem
  `import c "lib.so"`, sem `import <stdio.h>`, sem a assinatura `int main()`.
- Parser sem a tabela `g_ponteiros` e sem desreferência `*p` especial.
- Compilador sem `cabs_c`, `c_fontes`, `nc_fontes`, `c_libs`, `nc_libs`,
  `c_decls_*`, `liga_globais_c`, `declara_import_c`, `guarda_fonte_c`.
- VM sem `PSCTipo`, `PSCaixa`, `PSCFuncObj`, `OBJ_CAIXA`, `OBJ_CFUNC`,
  `chama_cfunc`, `nova_cfunc`, `ps_c_*`, e sem os opcodes `CAST_INT`,
  `CAST_FLO`, `ADDR`, `DEREF`, `DEREF_SET`.
- Editor sem a tabela `"c"` do `--metadata`.

---

## 3. Defeitos CONFIRMADOS e ainda abertos

### 3.1 `Tipo[] nome = [...]` da linguagem (grave — é da doc)

```
int[] v = [1]      -> SyntaxError
str[] nomes = []   -> SyntaxError
```

A doc (`docs/linguagem/02-tipos-e-valores.md`, seção 2.6) ensina
`int[] notas = [7, 8]`. O parser **perdeu o ramo** que trata `T ( '[' ']' )`
seguido de nome — ele existia junto do bloco de declaração tipada que foi
removido com o C. Não tem nada a ver com o C: `int[]` é da Jinga.

**O que fazer**: no ramo iniciado por `eh_tipo_kw_decl(t)`, antes da
declaração tipada simples, reintroduzir:

```c
if (colchete_vazio(p, 1)) {                    /* T[] nome = valor */
    const char *elem = tipo_retorno_dup(p, t);
    char rot[160];
    snprintf(rot, sizeof rot, "%s[]", elem ? elem : "");
    p->pos += 3;                               /* tipo [ ] */
    PSToken *nt = atual(p);
    const char *nome = exige_nome(p, "variavel");
    if (FALHOU(p)) return NULL;
    if (!checa_op(p, "=")) { perro(p, "declaracao de variavel exige '='", onde_falta(p, nt)); return NULL; }
    p->pos++;
    PSNode *n = ps_node_novo(p->arena, N_VAR_DECL, nt->line, nt->col);
    n->texto = nome;  n->texto2 = dup_str(p, rot);
    n->a = expressao(p);
    return n;
}
```

e `colchete_vazio()`:

```c
static int colchete_vazio(P *p, int k)
{ return espia(p, k)->type == T_LBRACK && espia(p, k + 1)->type == T_RBRACK; }
```

O tamanho fixo (`byte[12] b = []`, que o dono quer manter) é o mesmo ramo com
`T_INT` entre os colchetes; o tipo guardado continua `byte[]` e o tamanho vai
em `n->texto3`.

**Teste**: `int[] a = [1]`, `str[] b = []`, `byte[12] c = []`, item errado
(`int[] a = ["x"]` → AttributedValueError), `addEnd(a, 2)`.

### 3.2 `Tipo[N] nome = [...]`

Mesmo lugar, com o número entre os colchetes. Ver 3.1.

---

## 4. O que o dono pediu e NÃO foi feito

### 4.1 Símbolo do token (a frente interrompida)

O pedido: nenhum código pergunta por **texto** de token. Hoje:

- `ps_parser.c`: **70** comparações `strcmp(t->texto, "...")`;
  `checa_kw(P*, const char*)`, `aceita_kw(P*, const char*)`,
  `checa_op(P*, const char*)` — todas por texto.
- `VM`: `erro_tipo` é `char[64]` e o `catch` compara nome (`excecao_eh`).
- `compilador`: `tp_de()` devolve `const char *` (`"int"`, `"str"`…).

**Plano executável** (na ordem; cada passo fecha com `make pool` e um caso de
fumaça):

1. **Tabela única** `vm/ps_kw.def`, uma linha por palavra-chave:
   `KW(if)`, `KW(funct)`, … O enum `PSKwType` e a tabela de grafias saem dela
   (`#define KW(g) KW_##g,` + `#define KW(g) #g,`). Uma tabela, dois leitores.
2. **`PSOpType`** com `TOKADD = 1` … (o **0 é reservado**: `TOKADD = 0` e
   `KW_if = 0` já colidiram com "sem símbolo" e foi a causa do regresso).
3. **Campo** `int32_t simbolo;` em `PSToken`. O lexer grava:
   `T_KW` → `PSKwType`, `T_OP` → `PSOpType`, separadores (`(`,`)`,`,`,`:`,`.`)
   também recebem símbolo.
4. `ps_tok_simbolo(const PSToken*)` cobre `T_KW`, `T_OP` e os IDENT especiais
   (`static`, `nonnull`, `base`, `_`, `run_selfwith_`, `__name__`), que ganham
   símbolo **fora** do espaço dos `KW_*` (a partir de 700).
5. Trocar as 70 chamadas **uma função por vez**, com `make pool` e
   `./pool -e 'int x = 2'` depois de cada uma. NUNCA trocar em lote: foi o
   erro desta sessão e gerou horas de conserto de parênteses.
6. `--metadata` e `editor/vscode/server.js` publicam/consomem a mesma tabela.

**Ordem de segurança**: 1→2→3→4 são aditivos (o código antigo continua
funcionando); só o 5 muda comportamento, e aí `./testar` inteiro depois de
cada função trocada.

### 4.2 Tipo de erro de runtime como enum (o pedido original)

`vm/jinga_vm.c:1391`: `char erro_tipo[64]`. **220** sítios escrevem nele
(143 `snprintf(vm->erro_tipo, ...)`). A tabela `EXCECOES[]` (33 linhas, com o
pai de cada uma) já existe — falta:

1. `enum { TIPO_ERR_EXCEPTION, TIPO_ERR_OSERROR, … }` gerado de um
   `.def` (mesma técnica do `ps_kw.def`), com `TIPO_ERR__N`.
2. `erro_tipo` → `int32_t erro_tipo_id;`.
3. Macro de erro que recebe o **ID**:
   `#define ERRO_T(vm, ID, ...)`; os 143 sítios passam a
   `ERRO_T(vm, TIPO_ERR_ZERO_DIV, "...")`.
4. `catch`: `id == pedido || ancestral(id, pedido)` — o `ancestral` usa
   `EXCECOES[id].pai` (que vira `int`), não `strcmp`.
5. A grafia (`"ZeroDivisionError"`) só em `ps_tipo_erro_nome(int)`.
6. `ps_retornos.h` (`ps_excecao_eh(const char*, const char*)`) muda para IDs,
   junto do `catch` do compilador.

**Volume**: 143 sítios mecânicos; dá para fazer por arquivo, um por vez, com
`make pool` entre eles. É o único jeito seguro.

### 4.3 Tipo de expressão no compilador como enum

`tp_de()` devolve `const char *` em **36** chamadas e **28** retornos de
literal. `ps_tipos.def` já tem o enum (`PS_TIPO_*`). Trocar por
`PSTipoId` e usar `ps_tipo_canonico` só na mensagem. **Depois** de 4.2 (os dois
mexem em mensagem de erro).

---

## 5. Regras de trabalho que esta sessão violou (para não repetir)

1. **Não remover bloco por índice de linha.** Fragmentou o arquivo duas vezes.
2. **Um passo, um `make pool`, um caso de fumaça.** Só lote no fim.
3. **A suíte lê `jinga` do PATH**: `sudo cp pool /usr/local/bin/jinga` antes.
4. **`git checkout -- arquivo` apaga o que o dono apagou.** Reverter com
   stash nomeado.
5. **Bump de versão + doc no mesmo commit** do conserto (`CLAUDE.md`).
6. **Falha nova = caso novo na suíte** no mesmo commit.

---

## 6. Ordem de execução recomendada

1. **3.1 / 3.2** (`Tipo[]` da linguagem) — é o único defeito da doc que a
   limpeza do C deixou. Pequeno e verificável.
2. `make check` completo, verde com JIT e sem JIT.
3. **4.1** símbolo do token, passo a passo (seções 1→6 acima).
4. `make check` verde.
5. **4.2** enum do tipo de erro.
6. **4.3** tipo de expressão do compilador.
7. Doc (`docs/LANGUAGE.md`, seção de erros) + bump em cada item.

---

## 7. Medição da suíte (rodada com o binário desta árvore)

Régua: `./testar` com JIT e `JINGA_TESTE_JIT=0 ./testar`.

| Rodada | Casos | Falhas |
|---|---:|---:|
| com JIT (`/tmp/r1.log`) | 10.456 | **49** |
| sem JIT (`/tmp/r2.log`) | 10.456 | **49** |

As 49 são as mesmas nas duas rodadas (o motor e o JIT concordam). Agrupadas
por causa:

| Grupo | Nº | Causa | O que fazer |
|---|---:|---|---|
| **C removido** | 43 | casos `C: …`, `C-INST: …` e `metodo na forma do C` | **esperado**: são testes do recurso C que saiu. Cada um sai da suíte no mesmo commit, e o item sai de `teste/portoes_conhecidas.txt`. NÃO consertar o motor para eles passarem. |
| **`Tipo[]` da linguagem** | 5 | `int[] guarda int e cresce`, `str[] guarda str`, `int[] recusa item…`, `addEnd em int[]…`, `int[] recusa lista…` | **defeito real** — seção 3.1. É da doc, não é do C. |
| **`else if`** | 2 | `else if diz que a condicao nova e o elif` / `else if na linha de baixo` | **defeito real** — a frase `'else if' nao existe…` sumiu do parser junto com um dos blocos removidos. Recolocar a recusa no `statement_no`, no mesmo lugar da recusa de `action`/`reaction`. |
| **`int v[3]`** | 1 | `int v[3] continua sendo o array do C` | esperado: o array do C saiu. Sai da suíte com os 43. |
| **diferencial #667** | 1 | `dif #667`: saída esperada `1`, obtida vazia | investigar depois dos outros: é o teste que compara AST/bytecode entre duas execuções. |

Ou seja: **8 falhas são defeito do motor** (5 de `Tipo[]` + 2 de `else if` +
1 do diferencial) e **45 são casos de teste do C que devem sair da suíte**.

Ainda não rodei `make check` completo (P1–P4). Ele depende dos 8 acima.

---

## 8. Ordem revisada (com o número medido)

1. `Tipo[]` / `Tipo[N]` (seção 3.1) — 5 casos.
2. Recusa do `else if` — 2 casos.
3. Investigar `dif #667` — 1 caso.
4. Remover da suíte os 43 do C (e o `int v[3]`, que é do C) no mesmo commit
   que documenta a saída do C.
5. `make check` verde, com e sem JIT.
6. Frente de símbolo (seção 4.1), passo a passo.
7. Enum do tipo de erro (seção 4.2).
8. Tipo de expressão do compilador (seção 4.3).
