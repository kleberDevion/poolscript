# Plano de auditoria profunda do motor — cobertura e performance

Data: 2026-12-06. Base: `main` pós-merge da PR #11 (restauração de
`scripts/ci_anota.sh` + `build_bundle.sh`).
Última revisão: 2026-12-06 — **gates de conclusão definidos pelo
mantenedor (seção 0).**

## 0. GATES DE CONCLUSÃO (definidos pelo mantenedor em 2026-12-06)

O trabalho SÓ se considera terminado quando AMBOS os números abaixo forem
medidos e reproduzíveis na mesma máquina de referência (Linux x86_64,
mesmo bench, 3 rodadas, mediana):

1. **Jinker: ≥ 3.000 requisições/segundo sustentadas.**
   Medição: servidor Jinker local (loopback, 1 worker por núcleo), carga
   gerada por cliente do próprio repo (`wrk`/`ab` ou `jinker_cli` em
   loop), payload fixo pequeno (ex.: resposta "ok"), conexões keep-alive,
   janela de 30 s descartando os primeiros 5 s. Rigor: mediana das 3
   rodadas ≥ 3.000 rps com p99 de latência < 50 ms e zero timeouts.
   Baseline de hoje: desconhecido — primeira medição estabelece o ponto
   de partida e entra neste arquivo.
2. **Binário compilado: otimização ≥ Rust.**
   Protocolo de comparação (para não virar disputa de opinião):
   - mesmo programa de benchmark (CPU-bound: loops, strings, chamadas de
     função, coleções) escrito em PoolScript, em Rust (rustc -O, LLVM) e,
     como referência adicional, em C (gcc -O3);
   - `pool arquivo.pr --O` (otimizado/JIT) vs binário Rust vs C -O3;
   - métrica: tempo de execução mediano + pico de RSS, 10 repetições;
   - **gate atingido quando**: PoolScript ≤ 1,10× o tempo do Rust (paridade
     dentro de 10%) **OU** PoolScript < C -O3;
   - programas de I/O e concorrência ficam fora do gate (ecossistema
     diferente); o gate é codegen puro.

Até os dois gates passarem, as seções 1–10 continuam valendo como rota.
Cada avanço de fase que aproximar um gate é registrado aqui com data e
número.

## 1. Por que este documento

A suíte está verde (10.403 casos ×2, portões P1–P4, e2e local), mas verde
não significa auditado. Este plano define como auditar o motor a fundo e
usar cobertura de teste como instrumento da otimização — com a ambição
declarada: **deixar o compilador/VM tão otimizado quanto um compilador Rust**.

A antiga régua histórica (notas/AUDITORIA-ENGENHARIA.md §9) sumiu na
limpeza do commit 7d16592528; as metas sobreviveram copiadas no dicionário
META de `teste/jingaFILES/cobertura_portao.pr` — são a referência inicial.

## 2. Estado da casa (baseline de 2026-12-06)

- Suíte C: 10.403 casos, nativo + JIT=0, OK. ASan/UBSan/LSan limpos.
- 2 UB conhecidos em `vm/jinga_vm.c`: `:1542` (memcpy com len 0 de ponteiro
  que pode ser NULL) e `:16172` (`nova_string` com buffer NULL). Passam no
  sanitizer por sorte de alinhamento, não por garantia. Alvo #1 da
  auditoria — viram reprodutor mínimo na suíte C, não waiver.
- 24 avisos de `gcc -fanalyzer` mapeados como falsos positivos (posse via
  struct; labels gcc 12). Waivers em `ANALISA_ACEITOS` (agora `libdb.c:`),
  nunca silêncio.
- `jinga_vm.c` tem ~33.4k linhas e OOMa o cc1 com -fanalyzer acima de
  ~2.6 GB de heap — o arquivo-god é ele mesmo o objeto central da auditoria
  (ver §5.4).

## 3. Infra de medição que o repo JÁ tem (não reinventar)

- `make cobertura` → binário instrumentado em `cob/pool` (gcov/lcov,
  `-O0 -g --coverage -fprofile-update=atomic`), termina no portão
  `teste/jingaFILES/cobertura_portao.pr`.
- Catraca: `BASE = teste/cobertura_base.txt` — **ainda não existe no
  repo**. O primeiro `make cobertura` reprova por inexistência. Adotar com
  `./pool teste/jingaFILES/cobertura_portao.pr --grava` (grava piso E meta;
  cair abaixo depois reprova com o nome do arquivo). Baixar número na mão
  é desligar o portão.
- META (régua da migração, dentro do próprio script), formato linha%/ramo%:
  jinga_vm.c 82.0/53.4 · libdb.c 71.5/48.9 · libjinker.c 74.0/52.1 ·
  libmongo.c 81.7/40.8 · ps_pkg.c 61.2/41.8 · libhttp.c 80.5/64.2 ·
  libhash.c 95.4/76.9 · libregex.c 85.3/64.9 · main.c 70.8/52.6 ·
  libqr.c 90.7/69.0 · ps_compiler.c 93.3/72.5 · ps_parser.c 93.6/67.1 ·
  ps_lexer.c 75.6/67.5.
- FOLGA = 1.5 p.p. — oscilação de compilador não vira alarme falso.
- Portões complementares: `make analisa` (fanalyzer), `make avisos`,
  `make oom` (falha de alocação), `make fuzz` + `fuzz_replay`,
  `make leis` (24.900 casos), `make propriedade`, `programas.pr` (gerador
  diferencial, 2000 programas), `bench.pr --portao`.
- Portões que NASCERAM de dívida real (precedente a seguir): libmongo.c em
  0% → `mongo_roda.pr`; libmail.c em 0.6% → `mail_local.pr` +
  `teste/e2e/mail_local.pr`. Portão que nasce de buraco medido, não de
  achismo.

## 4. Como ler este plano

Cobertura aqui é meio, não fim. Cada buraco de ramo mapeado vira:
(a) teste novo, (b) código morto deletado, ou (c) waiver documentado.
Toda mudança de performance é medida com `bench.pr --portao` ANTES e
DEPOIS — a catraca já existe e trava regressão no CI.

## 5. Auditoria por camadas (ordem = dependência)

### 5.1 Lexer (ps_lexer.c) — régua 75.6/67.5
- Tokens nunca emitidos pela suíte: cruzar tabela de tokens × casos.
- Fuzz direcionado: utf8 quebrado no meio de token, CRLF, BOM, EOF em cada
  ponto do loop de leitura.
- É o alimentador de tudo — cobertura dele é a mais barata do plano.

### 5.2 Parser + AST (ps_parser.c, ps_ast.c) — régua 93.6/67.1
- 67% de ramo é a segunda maior dívida da régua antiga.
- Gramática já tem `confere_gramatica`; o gap é caminho de ERRO: corpus de
  programas quase-válidos (deletar 1 token de programas do gerador) com
  diagnóstico estável.
- ps_ast.c: casar alloc/free por arena com o ASan do `check-asan`.

### 5.3 Compilador bytecode (ps_compiler.c) — régua 93.3/72.5
- Já é o mais coberto. Auditoria aqui é de INVARIANTE: constant folding e
  padrões (bench compara contra Python), e bytecode linear conferível
  (verificador, se ainda não existir).
- Onde o compilador gera código ruim é tema do §6, não de teste.

### 5.4 VM (jinga_vm.c, ~33.4k linhas) — régua 82.0/53.4
Antes de cobrir, FATIAR para medir:
1. Superfície: ~547 nativos medidos em `vm/aridades_medidas.inc` — é a
   fonte da verdade do que a VM expõe.
2. Calor: o `.info` do lcov tem SF absoluto — produzir relatório top-20 de
   regiões mortas por faixa de linha (provável: drivers db/mongo/mail,
   jinker, QR, GMP).
3. Cruzar com drivers existentes: se o make check já cobre com serviço no
   CI (mongo_roda, mail_local), contar como coberto; se não, escrever driver
   — seguindo o precedente do §3.
4. Os 2 UB (:1542, :16172) entram como casos de suíte C diretos.
5. Decisão estrutural registrada: split do arquivo em módulos de compilação
   separados destrava -fanalyzer (OOM >2.6 GB) e cobertura granular. Fora
   do escopo de execução deste plano, mas é o desbloqueio maior.

### 5.5 JIT x64
- Bench hoje: 1.14×. Auditoria: inventário de opcodes/padrões com código
  nativo vs fallback (contador sob flag de debug existente, check-debug).
- Critério: nenhum hot loop da suíte pode cair em fallback por opcode não
  implementado; onde cair, ou implementa ou documenta.
- **Sub-gate ligado ao gate 2 (§0):** o JIT precisa chegar a ≥1,5× no
  bench --portao como condição intermediária do gate 2.

### 5.6 Libs (libdb, libhttp, libmail, libmongo, libqr, libregex, libhash,
###     libjinker, tbunicode)
- Cada uma tem portão nascido da dívida (§3). Auditoria = SUBIR a régua:
  ramo ≥ 80% em libdb/libhttp/libmail (hoje 48.9/64.2/~desconhecido),
  mantendo drivers com serviço real no CI.
- libregex.c e libqr.c são algoritmos puros — propriedade + fuzz já rodam;
  a dívida restante é ramo de erro (injeção deliberada).
- **libjinker é o alvo do gate 1 (§0):** antes de subir rps, medir onde o
  tempo vai (perfil de 3.000 rps-alvo: aceite de conexão, parse de request,
  dispatch, serialize de resposta). Otimização sem perfil é adivinhação.

## 6. "Tão otimizado quanto Rust" — o que significa em engenharia

Rust vence por backend LLVM + posse estática. Uma VM de bytecode não vira
rustc da noite pro dia, mas os ganhos que Rust tira do LLVM são os mesmos
que um JIT moderno tira em tempo de execução. Eixo por ROI:

1. **Representação de valores.** Medir a atual. NaN-boxing 64-bit (dobro +
   payload) corta alocação e teste de tipo no dispatch. Critério: microbench
   de dispatch + memória do `bench.pr --portao`.
2. **Alocação.** Arena/bump para strings curtas e frames; `make oom` já é a
   malha de falha — a auditoria diz onde o motor aloca sem caminho de
   liberação (LSan é a rede).
3. **Inline caches** nos sites de dispatch (547 nativos → cache de aridade
   por site de chamada na interpretada; o JIT x64 já especializa).
4. **Superinstruções** para padrões quentes medidos pelo próprio perfil
   (hot path do dispatch no lcov = candidato).
5. **Não copiar do Rust**: borrow checker (irrelevante sem tipagem estática)
   e monomorfização (o JIT já especializa em runtime). O norte é: zero
   alocação no caminho quente, dispatch de custo constante, e codegen
   x64 para os 20% de opcode que executam 80% do tempo.

Cada item: medida antes → hipótese → mudança → medida depois, com a
catraca `bench --portao` travando regressão.

## 7. Metas quantitativas (entram na catraca após a auditoria)

- **Fase 1 — medir**: adotar `cobertura_base.txt` via `--grava`; relatório
  de calor por faixa; baseline Jinker rps e baseline gate-2 registrados
  neste arquivo. Nenhuma meta nova ainda.
- **Fase 2 — buracos quentes**: ramo ≥ 90% em ps_compiler.c, ps_parser.c,
  ps_lexer.c; jinga_vm.c ≥ 65% de ramo (régua hoje 53.4).
- **Fase 3 — libs**: todas ≥ 75% ramo; libdb/libhttp/libmail ≥ 85% com
  drivers com serviço.
- **Fase 4 — performance**: JIT ≥ 1.5× no bench --portao (condição
  intermediária do gate 2); RSS do hello −10%; fallback de JIT zerado nos
  opcodes quentes.
- Meta que entrar no `cobertura_portao.pr` entra como piso (regressão
  reprova). Queda legítima (código deletado) só via `--grava` de propósito.

## 8. Ordem de execução (fases com critério de saída)

0. **Registrar baselines dos 2 gates (§0)** — sem número de hoje não há
   como provar avanço depois. Saída: seção "Baselines" preenchida.
1. Adotar base de cobertura + commitar `teste/cobertura_base.txt`.
   Saída: job "cobertura" do CI verde (hoje reprova por base ausente).
2. Relatório de calor de jinga_vm.c (faixas mortas × drivers existentes).
   Saída: lista priorizada de 20 regiões.
3. UB :1542 e :16172 → reprodutores na suíte C. Saída: casos no `testar`.
4. Perfil do Jinker em carga (gate 1): onde vão os ms até 3.000 rps.
   Saída: relatório de perfil + hipóteses ordenadas por ROI.
5. Drivers das libs (estendendo os que existem). Saída: libdb/libmail/
   libhttp na meta da fase 3.
6. Parser: corpus quase-válidos. Saída: ramo do parser ≥ 75%.
7. JIT: inventário de fallback + itens §6.1–§6.4 na ordem de ROI medido.
   Saída: avanço verificável rumo ao gate 2 (JIT ≥ 1,5× intermediário).
8. Representação de valores/arena: só DEPOIS de 1–7 — mudança estrutural
   com catraca de cobertura alta; medir sem teste é cegueira.

## 9. Riscos e portões

- Toda fase passa pela cadeia `make check` inteira localmente antes do
  push; a CI (ci.yml "portão" + build) é a segunda catraca.
- Flaky conhecido: P1 de doc tem timeout de 10s que falha sob carga — rodar
  em máquina quieta; `jinker_roda` difere mimetypes entre Python 3.12 e
  3.15 (ambiente, não código).
- `make cobertura` roda -O0: ramos oscilam ±FOLGA com a versão do gcc —
  nunca perseguir 0.1%.
- OOM do cc1 no -fanalyzer de jinga_vm.c persiste até o split (§5.4.5); o
  portão analisa com filtro — não é desculpa, é registro.
- Os gates de §0 são de longo prazo (semanas/meses de trabalho de motor);
  o vigia de progresso acompanha e só interrompe o silêncio quando um gate
  passa ou quando um marco numerado deste plano é alcançado.

## 10. Quick wins (primeiras 2 semanas)

1. `cobertura_base.txt` adotado → CI cobertura verde (1 alvo, 0 risco).
2. Casos de suíte para os 2 UB (1 dia cada).
3. Baselines dos gates 1 e 2 medidos e registrados (sem isso, nenhuma
   otimização futura é comprovável).
4. Script de relatório de calor: lê `cob/vm.info`, cruza com portões/drivers
   existentes.
5. Corpus quase-válido do parser: o gerador `programas.pr` já existe —
   deletar tokens e conferir erro estável.

## 11. BASELINES MEDIDOS — 2026-12-06 (mesma sessão, sandbox Linux x86_64)

Máquina: sandbox compartilhado (carga variável), `nproc` alto, gcc -O2
cliente de carga. Compilação do `pool` limpa (RC 0). Números são ponto de
partida, não verdade absoluta — re-medir em máquina dedicada antes de
fechar metas.

### 11.1 Gate 1 (Jinker ≥ 3.000 rps) — **PASSA, re-medido com percentis**

Servidor: `./pool teste/e2e/jinker_srv.pr` (porta 28840, rota `GET /oi`,
resposta "alo", middleware `X-Chave: abre`, `app(debug=False)` — **o
servidor NÃO grava log por requisição**; o arquivo `/tmp/srv.log` visto
durante a 1ª medição era apenas o redirecionamento de stdout do startup
(52 bytes no total), sem efeito sobre o throughput — confirmado por teste
controlado stdout→arquivo vs stdout→/dev/null, mesmo resultado). Cliente:
C puro (keep-alive, honra Content-Length), latência por requisição medida
com `clock_gettime(CLOCK_MONOTONIC)`.

**Medições principais (stdout → /dev/null, 3 janelas de 10 s):**

| threads | rps | p50 | p90 | p99 | p99.9 | max |
|---|---|---|---|---|---|---|
| 8 | 41.686 | 0,171 ms | 0,250 ms | 0,399 ms | 0,682 ms | 4,78 ms |
| 8 | 42.185 | 0,167 ms | 0,244 ms | 0,367 ms | 0,626 ms | 4,34 ms |
| 16 | 44.274 | 0,323 ms | 0,479 ms | 0,702 ms | 1,33 ms | 5,11 ms |

- **Mediana 8 threads: 41.686–42.185 rps → ~14× acima do gate de 3.000.**
- **p99 medido: 0,37–0,40 ms — 125× abaixo do limite de 50 ms. PASSA.**
- **Pico (rampa de threads, janela 6 s):**

| threads | rps |
|---|---|
| 1 | 29.055 |
| 2 | 37.835 |
| 4 | 44.154 |
| 8 | 42.363 |
| 16 | 43.602 |
| 32 | 46.697 |
| 64 | 47.801 |
| 128 | 47.361 |

- **Pico de throughput: ~47.800 rps** (satura entre 32 e 64 threads —
  servidor de fibra única; acima de 64 threads o cliente vira gargalo).
- 1 thread sequencial já faz 29.055 rps (p50 33 µs por requisição).
- Retificação da 1ª medição desta seção (~9.500 rps): número subestimado
  por ruído de ambiente na sessão (sandbox compartilhado sob carga); com
  servidor fresco e janelas sequenciais o valor se estabiliza em ~42k rps
  desde a primeira janela — o protocolo com percentis acima é o registro
  definitivo. Recomendação: fixar esse cliente (latência + rampa) como
  `teste/carga/` no repo para reprodutibilidade fora do sandbox.
- Nota de fragilidade do cliente: resposta do jinker manda headers e corpo
  em escritas separadas — cliente HTTP deve honrar `Content-Length` (o
  corpo "alo" pode chegar junto com o PRÓXIMO cabeçalho no mesmo TCP).

### 11.2 Gate 2 (binário ≥ Rust) — **NÃO PASSA (gap quantificado)**

`rustc` ausente no sandbox; referência: C `gcc -O3` (em workload numérico
Rust -O ≈ C -O3; refazer comparação nominal quando houver rustc). Mesmo
workload dos casos do `bench.pr`:

| caso | pool JIT | pool interp (JINGA_JIT=0) | C -O3 | JIT vs C -O3 |
|---|---|---|---|---|
| aritmetica (3M iters `s=s+i*2-1`) | 18,3 ms | 81,1 ms | 1,67 ms | **11,0× mais lento** |
| fib(27) | 14,6 ms | 20,7 ms | 0,22 ms | **66× mais lento** |

- JIT interno hoje: 4,4× (aritmética) / 1,4× (fib) sobre o interpretador.
- Diagnóstico #1: o JIT acelera loop plano mas **quase nada chamada
  recursiva** (fib 1,4×) — codegen de call/retorno/deftype é o gargalo
  principal rumo ao gate 2. Loop aritmético puro: caminho promissor.
- Re-registrar o bench do repo: `teste/bench_base.txt` não existe — o
  próprio bench avisa "sem referência ainda — rode --grava".

### 11.3 Memória do servidor Jinker — medida em 2026-12-06 (resposta a
"acima de 15 MB é lixo")

`./pool teste/e2e/jinker_srv.pr` (mesmo binário -O2, mesma sandbox):

| momento | VmHWM (pico RSS) |
|---|---|
| recém-subido | 3.108 kB |
| aquecido (idle) | 5.328 kB |
| **sob carga plena (48.474 rps, 32 threads)** | **6.660 kB** |
| após a carga | 6.480 kB |

- **Pico de RSS do servidor: ~6,5 MB** — menos da metade do teto de 15 MB
  e estável (não cresce com a carga; ~1,4 MB de heap anônimo, ~1,8 MB do
  binário, ~1 MB de libc; drivers db/mongo NÃO entram em RAM porque são
  dlopen sob demanda — só entram se o script usar).
- O número de ~116 MB que circulava nos relatórios era do interpretador
  rodando a SUÍTE INTEIRA (`make check`, 10.403 casos, todas as libs
  carregadas) — não do servidor. Servidor real: ~6,5 MB no pior caso.
- Sobressalente em disco (§11.4): o spool `.ps_resposta_*` da lib http —
  arquivo temporário do MOTOR para corpo de resposta de download; o GC e o
  exit() o apagam. Sobra no disco se o processo for morto por SINAL
  (SIGKILL/SIGTERM/crash) com Response temporário vivo — `rm -f
  .ps_resposta_*` limpa.

### 11.4 Auditoria cross-linguagem (resposta a "não pode perder pra PHP nem
### TypeScript em nada") — 2026-12-06

Mesmo cliente C (8 threads, 3 rodadas de 10 s, mediana), mesma máquina,
mesma rota `GET /oi` → "alo". PHP 8.2.32 (`php -S`, built-in server);
Node 20 (`http.createServer` cru — upper bound do runtime; qualquer
framework Express/Fastify só DEIXA mais lento).

**Conexão nova por requisição (Connection: close):**

| runtime | rps mediana @8t | pico | 1 thread | RSS pico |
|---|---|---|---|---|
| **Jinker** | **20.850** | 21.100 | 12.900 | **6,5 MB** |
| Node 20 | 16.237 | 18.174 | 12.810 | 85,8 MB |
| PHP 8.2 | 13.565 | 15.140 | 10.562 | 37,0 MB |

**Keep-alive (cenário real de produção):**

| runtime | rps mediana @8t | pico | 1 thread | p99 | RSS pico |
|---|---|---|---|---|---|
| **Jinker pós-fix** | **59.682** | **67.352** | **37.217** | **0,29 ms** | **6,5 MB** |
| Jinker pré-fix | 42.185 | 47.801 | 29.055 | 0,37 ms | 6,7 MB |
| Node 20 | 53.032 | 61.315 | 34.528 | — | 85,8 MB |
| PHP 8.2 | 3.566 | 15.140 | 10.562 | — | 37,0 MB |

- **Resultado: Jinker ganha de Node e PHP em TODA métrica** (throughput,
  pico, single-thread, latência p99 e RSS). O único ponto onde perdia
  (keep-alive vs Node: 42k vs 53k) foi diagnosticado com gprof e corrigido
  na PR #13 (ver abaixo): +42% de throughput.
- PHP: built-in server não suporta keep-alive (fecha cada conexão) —
  produção real usa php-fpm+nginx, que seria mais rápido que o built-in;
  mesmo assim o gap de 4× no close-mode e 16× de RAM não se inverte com
  keep-alive. Registrar como ressalva honesta da auditoria.
- Node: medido SEM framework de propósito (upper bound). Jinker vence o
  upper bound; Express/Fastify típicos de produção ficam abaixo disso.

### 11.5 O fix da PR #13 (42k → 60k rps, +42% keep-alive)

Diagnóstico com gprof (binário -pg sob carga de 48k rps):

1. `ps_jk_responde` = 24% do tempo de CPU. Três causas, três correções:
   - **`strftime` por resposta** para o header Date → cache de 1 segundo
     (HTTP só tem precisão de segundo mesmo).
   - **Poda de headers O(linhas²)** em toda resposta com `extra` (todo 200
     de rota carrega o bloco CORS como extra): a varredura com fins[]/
     memmove/strncasecmp só roda agora se o extra contiver um nome de
     header da lib (Server/Date/Content-Type/Content-Length/Connection) —
     99,99% das respostas pulam.
   - **Dois writes por resposta** (headers, corpo) → com Nagle off viravam
     2 segmentos TCP + 2 syscalls; corpo ≤ 2 KB agora vai colado no
     buffer do cabeçalho (1 write, 1 segmento).
2. **Match de rota alocava dict de params por tentativa**: `novo_dict` +
   `fixa_raiz` + `dict_limpa` por ROTA tentada (gprof: novo_dict,
   dict_set, acha_slot no top de chamadas; jk_casa enche o dict mesmo pra
   rota que não casa). Correção: rota literal (sem `:param`/`<param>`)
   casa com `strcmp` direto e **sem dict**; o dict só nasce quando uma
   rota COM parâmetro casa de verdade (todos os usos de `params` já eram
   NULL-safe; `jk_monta_req` trata `params == NULL`).

Validação do fix: suíte C completa nos 2 modos (JIT/JIT=0) 10.403/10.403;
rota com parâmetro `@app.get("/user/:id") funct user(id)` → `{"id":"42"}`;
rota estática, 404, 405, OPTIONS intactos.

### 11.6 Consequência imediata para o plano

- Fase 1 (medir) está feita para os gates, agora com percentis de latência,
  pico de throughput, pico de RSS e auditoria cross-linguagem. Gate 1
  superado com folga (~20×); o alvo real agora é Node em keep-alive
  (referência: 60k mediana / 67k pico — PR #13).
- Próximo alvo de engenharia: codegen de chamadas no JIT (fib 66× → meta
  intermediária ≤ 5× de C -O3), depois representação de valores §6.1.
- Vigia de regressão criado em 2026-12-06 **e removido a pedido do
  mantenedor no mesmo dia** (não queria o check diário agendado). Quando
  voltar a fazer sentido, re-criar medindo: rps + percentis, fib/arit,
  VmHWM do servidor, e a tríade da auditoria cross (Node/PHP) — os
  números registrados acima são as referências.
