# Estado — tokens com símbolos (`obra/tokens-tipados`)

> **Histórico (checkpoint de 2026-11-29, ramo `obra/tokens-tipados`).**
> Não é a fila ativa de pendências: a fila priorizada fica em
> `notas/PENDENCIAS.md`; ver P2.8 para decidir o que ainda vale deste plano.

Atualizado em 2026-11-29. Base: `fdbd59bc` (`main`). Plano e decisões:
`notas/PLANO-TOKENS-SIMBOLOS.md`. Este arquivo é o checkpoint do que já está no
ramo: o que foi aplicado, o que está planejado e como seguir.

## 1. O que já foi aplicado

### Fase 1 — tabela única (concluída)

- `vm/ps_simbolos.def`: 64 palavras-chave, `True`/`False`/`Null`, 19
  multi-operadores, 13 single-operadores, 11 pontuações, 15 cores e 7
  identificadores contextuais. Cada linha tem categoria (`PS_CAT_*`) e flags
  (`PS_F_*`).
- `vm/ps_simbolos.h`: enum `PSSym`, struct `PSSimbolo`, categorias, flags e as
  consultas `ps_simbolo_por_texto`, `ps_simbolo_info`, `ps_simbolo_grafia`,
  `ps_simbolo_tem`, `ps_simbolo_cat`, `ps_simbolo_eh_keyword` e
  `ps_simbolo_por_flag`.
- `vm/ps_lexer.c`: `SIMBOLOS[]` gerada por inclusão do `.def`;
  `ps_lexer_keywords()` deriva da tabela.
- Conferido na época: 64 KW na mesma ordem, 15 cores, 19 multi-ops e os
  literais. Single-ops ficaram 13 porque `.`, `,` e `@` caem antes em
  pontuação.

### Fase 2 — lexer emite símbolo (concluída)

- `PSToken` ganhou `PSSym sym`; `texto` virou `const char *`.
- `le_ident`, `le_cor`, `le_punct` e `le_operador` consultam a tabela e
  preenchem `sym`.
- Símbolo fixo aponta para a grafia estática e não chama `guarda_texto`; só
  identificador, número e string alocam texto próprio.
- Removidos `KEYWORDS`, `CORES`, `MULTI_OPS`, `SINGLE_OPS` e `esta_na_lista`.
- `ps_lexer_free` só libera `texto` quando `sym == PS_SYM_NONE`.
- `ps_lexer.c`, `ps_parser.c`, `ps_compiler.c`, `ps_ast.c` e `main.c` compilam
  por arquivo.

### Fase 3 — parser por símbolo (quase fechada)

Aplicado:

- `eh_op_atribuicao(PSToken*)` e `eh_contextual_reservada(PSToken*)` decidem
  por flag, não por texto.
- `checa_sim`, `aceita_sim` e `checa_sim_em` substituíram `checa_kw`,
  `aceita_kw`, `checa_op` e `checa_op_em`. **Não há mais chamada às quatro
  antigas** (conferido por grep).
- `op_eh(t, PSSym)`.
- `eh_kw_funct` por `PS_SYM_FUNCT`; `eh_grafia_morta` por símbolo;
  `eh_mod_funct` por `PS_F_MOD`.
- `ps_parser_mods_de_posicao()` montado da tabela; `MODS_DE_POSICAO` removida.
- `kw_abre_expr(PSToken*)` por `PS_F_ABRE_EXPR`; `pode_iniciar_expr` e
  `fecha_operando` usam símbolo.
- `ps_parser.c` compila com
  `gcc -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Ivm -c`.

Ainda falta, na mesma fase:

- Converter os `strcmp(..., ->texto, ...)` restantes de palavra-chave/operador
  para `->sym`/flags. Hoje são ~100 `strcmp` no arquivo; a maioria é nome de
  identificador e **não** se converte. Os de KW/OP que faltam incluem:
  `async`, `public`, `private`, `static`, `self`, `base`, `to`, `count`,
  `each`, `await`, `is`, `in`, `model`, `enum`, `Entity`, `class`, `Class`,
  `pass`, `=`, `+=`, `-=`, `*=`, `/=`, `%=`, `++`, `--`, `+`, `-`, `~`, `**`,
  `===`, `!==`, `==`, `!=`, `<`, `>`, `<=`, `>=`, `//`.
- Manter como texto (nome, não símbolo): `def` (nome especial), `_`,
  `run_selfwith_`, `__name__`, `nome_arg`, `pn`, e `self` quando o token é
  `T_IDENT`.
- Trocar as listas locais por flags: `NAO_VALOR` (`PS_F_NAO_VALOR`),
  `CLAUSULAS` (`PS_F_CLAUSULA`) e `TIPOS` do `to` (`PS_F_TIPO_TO`).
- Usar a grafia estática em `dup_tok` onde couber.
- Conferir o contrato contra o ouro da Fase 0: `--tokens`, `--ast`,
  `--bytecode` e `--metadata`.

## 2. O que está planejado e ainda não começou

### Fase 4 — builtins em `.def`

- Criar `vm/ps_builtins.def` + `vm/ps_builtins.h`.
- `jinga_vm.c` gera `BUILTINS[]` e o enum por inclusão, com `static_assert` de
  ordem e tamanho.
- `--metadata.builtins` idêntico ao atual; `mede_aridades --confere` verde.

### Fase 6 — migração de tipos e docs (decisões do dono)

- `POST`/`PUT`/`DELETE` saem de `KEYWORDS`: são verbos HTTP usados como texto
  por `request`/`jinker`, não sintaxe. `GET`/`PUSH` ficam.
- Remover os 12 apelidos de `ps_tipos.def`: `string`, `String`, `integer`,
  `Integer`, `tuple`, `Tuple`, `dictionary`, `Dictionary`, `json`, `JSON`,
  `object`, `Long`.
- `flo` vira `float` canônico; `flo` sai sem apelido; `float` vira reservada;
  `to flo` vira erro.
- Builtin `flo()` vira `float()`.
- `type` continua palavra-chave reservada (e builtin `type(x)`).
- `json`/`JSON`/`object` viram identificadores; `json` continua módulo
  (`import json`, `json.parse`).
- Atualizar VM (strings/mensagens e `PS_TIPO(FLO, "float", ...)`), docs,
  testes, exemplos e scripts; rodar os portões de §5.2 do plano.

### Fase 5 (opcional, só com aprovação do dono)

- Operador na AST e `switch` no compilador.

## 3. Como seguir

1. Fechar a Fase 3: converter os `strcmp` de KW/OP e as três listas para
   flags; recompilar `ps_parser.c`.
2. No codespace, com link: `make check` nos dois modos (`JINGA_JIT=1` e
   `JINGA_JIT=0`) e comparação de `--tokens`, `--ast`, `--bytecode` e
   `--metadata` com o ouro da Fase 0.
3. Bump da versão e doc no mesmo commit de fechamento da fase.
4. Fase 4; depois Fase 6 em commit próprio, com os portões de §5.2.
5. Só então avaliar a Fase 5.

Comandos úteis no sandbox (sem link):

```bash
gcc -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Ivm -c vm/ps_lexer.c  -o /tmp/ps_lexer.o
gcc -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Ivm -c vm/ps_parser.c -o /tmp/ps_parser.o
```

## 4. Verificação feita neste checkpoint

- Compilam por arquivo: `ps_lexer.c`, `ps_parser.c`, `ps_compiler.c`,
  `ps_ast.c` e `main.c` (rc=0, sem warning novo).
- **Não** houve link, `make check` nem comparação de contrato: o sandbox não
  linka (proot) e `jinga_vm.c` não compila aqui (`swapcontext`/`closefrom`).
  O comportamento é **não verificado**.
- `vm/ps_versao.h` foi para 20.0.51 neste checkpoint, com `docs/Jinga.md`
  atualizado no mesmo commit. O comportamento continua **não verificado**.

## 5. Arquivos tocados no ramo

- Novos: `vm/ps_simbolos.def`, `vm/ps_simbolos.h`,
  `notas/ESTADO-TOKENS-SIMBOLOS.md`.
- Modificados: `vm/ps_lexer.h`, `vm/ps_lexer.c`, `vm/ps_parser.c`.
- Plano: `notas/PLANO-TOKENS-SIMBOLOS.md`.

## 6. Bloqueios

- Link, suíte e comparação de ouro dependem do codespace/VPS do dono.
- `gh` sem autenticação no sandbox; o push por HTTPS depende de credencial do
  ambiente.
