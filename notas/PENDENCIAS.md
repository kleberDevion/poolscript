# Pendências em ordem de prioridade

Estado após sync com `origin/main` em **2026-12-28** (`5ad0b907`).

Esta é a fila única de pendências do projeto. As fontes de detalhe continuam
sendo `notas/MODULARIZACAO-VM.md`, `notas/LIMITAÇÕES-JINGA-PARA-NEXT.md`,
`notas/PLANO-AUDITORIA-MOTOR-COBERTURA.md`, `notas/PORTOES.md` e os planos do
repo `poolscript-arquitetura` (`PLANO-VM-MODULAR.md`, `EXECUCAO.md`).
Quando uma nota antiga divergir desta lista, vale o estado medido no código e
esta ordem.

## P0 — fechar agora

### P0.1 — Validar e registrar os gates da `main` sincronizada

Os últimos commits funcionais de 2026-12-23 (`00a7e977`, `d77f932c`,
`5ad0b907`) acrescentaram catch-all no jinker, `request.query`,
`JinkerResponse.html`/`send(..., content_type)`, `str.substr`, `os.glob`,
`sys.stdin.is_eof` e pacote `__init__.pr`. O último registro completo de gate
em notas é anterior a esses commits (`6f7acf3b`/`533f48e`, P4 e Fase 5).

- [ ] compilar todos os bins: `make pool testar unidade pool-asan pool-debug
      pool-fuzz pool-oom`;
- [ ] rodar `scripts/verifica_extracao.sh` completo;
- [ ] rodar `make check` (P1–P4) e registrar o resultado em
      `notas/MODULARIZACAO-VM.md`/`EXECUCAO.md`;
- [ ] se algo falhar, abrir item de correção separado do próximo movimento
      (D2) e registrar o commit de origem.

### P0.2 — Concluir os ajustes do Flast (framework web)

O código do Flast (`frameworks/Flast/`) não vive neste checkout; os ajustes
do framework ficam no repositório/pasta dele. No motor, **não há item desta
lista que ainda seja bloqueante para o Flast SSR**: os contornos registrados
em `notas/LIMITAÇÕES-JINGA-PARA-NEXT.md` foram atendidos por
`00a7e977`/`d77f932c`/`5ad0b907` (ou já existiam):

- feito: catch-all `/<*resto>` e precedência de estáticos sobre parâmetro
  (`00a7e977`), `request.query` (`00a7e977`), `send` com `content_type` e
  `JinkerResponse.html` (`00a7e977`), `str.substr` (`00a7e977`), `os.glob`
  (`00a7e977`/`d77f932c`), `sys.stdin.is_eof` (`d77f932c`), pacote
  `__init__.pr` (`5ad0b907`), `.cookie()` em `JinkerResponse` (já presente);
- feito/documentado: `str.replace` sem `count` troca tudo e `count=0` não
  troca nada (`docs/str/replace/replace.md`);
- não é pendência: variádicos existem como `*args`/`**kwarg` (o contorno do
  Flast com listas é da API do framework); `print` não é builtin por decisão
  da linguagem (`post`).
- [ ] fechar os ajustes próprios do Flast no repo do framework;
- [ ] usar `notas/LIMITAÇÕES-JINGA-PARA-NEXT.md` só para o que restar de
      motor (P2.1–P2.6).

### P0.3 — Arrumar as notas antigas que ainda se dizem abertas

- `notas/A-FAZER-TIPOS-2026-12-09.md` diz no topo que os itens 2, 4 e 5 estão
  abertos, mas as seções já estão todas `FEITO`/canceladas. Corrigido nesta
  rodada.
- `notas/ESTADO-TOKENS-SIMBOLOS.md` é checkpoint de 2026-11-29 do ramo
  `obra/tokens-tipados`; não é fila ativa. Fica marcado como histórico até
  alguém decidir retomar ou arquivar (P3.1).

## P1 — modularização da VM (próxima fase pelo D3)

O plano manda uma fase por PR, com um TU novo, gate completo verde, diff de
movimento (D2) e registro em `notas/MODULARIZACAO-VM.md` e `EXECUCAO.md`.

### P1.1 — Fase 6: `vm/vm_async.c`

- mover `sched_roda` (as duas variantes), `PSFuturo`, await, `fib_offload`,
  estados `GER_*`, `ITER_DONO`/`DONO_SAI` e `roda_processo` (as duas);
- manter no núcleo o dispatch, `erro_runtime` e o que o goto do laço exige
  (D1);
- gate: suíte 10.435/10.435 em JIT=1 e JIT=0, `scripts/verifica_extracao.sh`
  completo (ASan + depurador), casos de tarefas/geradores e bench de tarefas;
- **risco:** médio-alto (dono de gerador na pilha e finally/using abertos).

### P1.2 — Fase 7: `vm/vm_jit.c`

- mover a ponte de compilação x64 inline no fim de `jinga_vm.c` para
  `vm/vm_jit.c` usando `ps_jit_x64.h`; o opcode de entrada fica no dispatch;
- gate: suíte JIT=1 e JIT=0 + bench JIT (fib/arit) sem regressão além do
  ruído medido.

### P1.3 — Fase 8: núcleo final e consolidação

- alvo de tamanho: `vm/jinga_vm.c` ≤ ~15.000 linhas (estado atual:
  25.710 linhas em `vm/jinga_vm.c`, 3.136 em `vm/jinker.c`, 390 em
  `vm/vm_excecoes.c`, medido em 2026-12-28);
- `make analisa` (`-fanalyzer`) limpo em `vm/` arquivo por arquivo;
- cobertura por TU novo, com relatório lcov e catraca atualizada;
- benchmark final (keep-alive + close + RSS) na mesma máquina, comparado ao
  baseline; atualizar `MAPA-PROJETO.md` no repo de arquitetura com números
  reais depois das fases 6–8.

## P2 — lacunas de linguagem/runtime pedidas pelo Flast (não bloqueiam hoje)

Itens que sobraram de `notas/LIMITAÇÕES-JINGA-PARA-NEXT.md`, em ordem de
impacto. Todos têm contorno atual no Flast; entram só se o mantenedor decidir
que valem sintaxe/implementação nova.

1. **`Nullable`/`Null` em variável tipada** (limitação 7): `Object x = Null`
   e qualquer tipo escrito ainda recusam `Null`; hoje o contorno é variável
   sem tipo. Precisa de decisão de sintaxe (`T?`/`Nullable<T>`), checador, VM,
   doc e testes. Decisão de linguagem primeiro.
2. **Import dinâmico / `import` dentro de funct** (limitação 2): pacote
   `__init__.pr` já foi feito (`5ad0b907`), mas `import (variavel)`/import
   dentro de função continua recusado; o Flast gera `flast.carregadores.pr`
   com um import estático por arquivo. Ideal: `import(caminho)` ou similar.
3. **`import * as NS`** (limitação 8): hoje recusado explicitamente; o Flast
   importa símbolo por símbolo com alias único. Implementar namespace de
   módulo exige mexer no parser/compilador/VM e na doc de imports.
4. **`__file__`/`sys.script_dir`** (limitação 17): hoje o Flast descobre a
   pasta via `os.pathFolder(sys.argv[0])` e grava caminhos absolutos no
   gerador. Adicionar `__file__` (ou equivalente em `sys`) elimina o contorno.
5. **JSX nativo no parser + escape automático + componentes com estado/SPA**
   (limitações 1, 13 e 19): maior custo e menor urgência, porque o Flast SSR
   já funciona com transpilador `.fhx` em Jinga (`tools/flast-jsx.pr`),
   `_JsxTag`/`_JsxComp`/`_JsxFrag` e `Filhos()`. Só fazer se JSX nativo virar
   meta de linguagem; SPA reativa é outro projeto.
6. **LSP de `.fhx` (limitação 18)**: é do lado do Flast (`tools/flast-lsp.pr`);
   `sys.stdin.is_eof` já foi resolvido (`d77f932c`) e a doc de `sys.stdin`
   atualizada. Não é pendência do motor.

Itens de documentação/baixa prioridade dos mesmos registros:

- **catch com nome maiúsculo** (limitação 9): `catch (E)` é lido como *tipo*
  chamado `E`, não como nome de variável; usar `catch (e)` (minúsculo) ou
  `catch (Exception e)`. Vale deixar isso explícito na doc de exceções; o
  motor já aceita `catch (e)` e `catch (Tipo e)`.
- `notas/A-FAZER-2026-12-14.md` e `notas/A-FAZER-TIPOS-2026-12-09.md` estão
  fechados; não reabrir sem pedido novo.

## P2 — performance/auditoria

### P2.7 — Gate 2 da auditoria: binário ≥ Rust/C -O3

`notas/PLANO-AUDITORIA-MOTOR-COBERTURA.md` §11.2 continua **NÃO PASSA**:
no mesmo workload, o JIT estava 11,0× mais lento que C -O3 em aritmética e
66× em `fib(27)` (o gate é ≤1,10× Rust **ou** < C -O3). Gate 1 do Jinker
(≥3.000 rps) já foi superado com folga. Trabalho ligado ao codegen de
chamadas do JIT e às Fases 7–8; registrar cada medição antes/depois na
mesma máquina.

### P2.8 — Triagem do plano antigo de tokens/símbolos

`notas/ESTADO-TOKENS-SIMBOLOS.md` (checkpoint de 2026-11-29) ainda lista
`strcmp` de KW/OP restantes, builtins em `vm/ps_builtins.def` e migração
`flo`→`float`. Parte desse plano foi superada/alterada desde então; antes de
executar, reconciliar com o código atual e decidir o que retomar. Não entra
antes das Fases 6–8.

## P3 — higiene e método

### P3.1 — Arquivar/atualizar notas históricas

- marcar `notas/ESTADO-TOKENS-SIMBOLOS.md` como histórico (ou retomar em
  P2.8);
- manter `notas/LIMITAÇÕES-JINGA-PARA-NEXT.md` com o status dos itens já
  feitos, sem reabrir os que têm contorno;
- manter `MAPA-PROJETO.md` sincronizado ao fim de cada fase de modularização.

### P3.2 — Sonda com agentes

Quando o gate e a base estiverem verdes, rodar a sonda de `notas/SONDA-METODO.md`
(duas rodadas seguidas sem defeito novo = base finalizada). É processo de
qualidade, depois das pendências de código.

## Já fechado (não repetir)

- Fase 3a–3e (drivers `drv_*.c`), Fase 4 (`vm/jinker.c`), Fase 5
  (`vm/vm_excecoes.c`), P4 da gramática (`docs/linguagem/gramatica.md` +
  `scripts/confere_gramatica.pr` verde);
- correção de memória do compilador (`6139c854`/`f249407d`): 1 milhão de
  linhas em todas as formas medidas abaixo de 1.000.000 KiB;
- `fix/eintr-posix` integrado na `main` (`a70308f4`);
- limitações do Flast resolvidas em 2026-12-23: catch-all, `request.query`,
  `JinkerResponse.html`/`send` com `content_type`, `str.substr`, `os.glob`,
  `sys.stdin.is_eof`, pacote `__init__.pr`;
- `notas/PORTOES.md`: catracas P1–P4 sem falhas conhecidas novas; Python
  228 casos / 0 pendentes (`teste/ClangFILES/casos_python.c`).
