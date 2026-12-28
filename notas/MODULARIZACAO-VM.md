# Modularização da VM: o que já saiu de `jinga_vm.c`

O plano **não mora aqui**: ele mora no repositório
[`kleberDevion/poolscript-arquitetura`](https://github.com/kleberDevion/poolscript-arquitetura)
(repositório privado). Lá estão os três documentos que este repositório cita:

| Documento | O que é |
|---|---|
| `MAPA-PROJETO.md` | AST/mapa do projeto: pipeline, módulos, mapa de calor de `jinga_vm.c` |
| `PLANO-VM-MODULAR.md` | o plano rígido em 9 fases: entrada/saída, gates, ordem de corte, rollback |
| `REGISTRO-DECISOES.md` | D1..D6: por que o dispatch não se separa, por que os drivers saem primeiro, por que a medição de performance é física e relativa à mesma máquina, etc. |

A regra do plano (D2) é **movimento, não reescrita**: cada fase tira um bloco
do `vm/jinga_vm.c` e o leva para um TU próprio, sem alterar uma linha de
lógica. O que muda é só o que atravessa a fronteira: `static` dentro do TU
vira `ps_vm_*` declarado em `vm/jinga_vm_interno.h`, porque agora o outro
arquivo o chama.

O gate de cada fase é o `scripts/verifica_extracao.sh` da Fase 0: compila,
roda a suíte com `JINGA_JIT=1` e `JINGA_JIT=0` (as contagens têm de bater),
roda o `make check-asan` e, quando existe, o programa do depurador.

## Fases

| Fase | O que saiu | Onde está agora | Commit neste repo |
|---|---|---|---|
| 1 | Os tipos do núcleo (VM, Value, structs dos objetos, macros da fronteira, SBuf/JSON) | `vm/jinga_vm_interno.h` | `7310cbf` |
| 2 | O depurador inteiro (o bloco `dbg_*`, o Debug Adapter Protocol) | `vm/vm_debug.c` | `493ef9a` |
| 0 | O script do gate | `scripts/verifica_extracao.sh` | `86b4eaa` |
| 3a | O driver do módulo `qrcode` (QRFile, QRImage, o builder QRCode, `MOD_QRCODE`) | `vm/drv_qr.c` | `(ver git log)` |
| 3b | O driver do módulo `mail`: MailServer, MailMessage (MIME), MailReader (SMTP/IMAP), construtores, `MOD_MAIL` e finalizers | `vm/drv_mail.c` | (ver git log) |
| 3c | O driver do MongoDB: `MongoConnection`/`MongoCollection`, find/insert/update/remove/count, offload em fibra, `ps_mongo_connect` e finalizers | `vm/drv_mongo.c` | (ver git log) |
| 3d | O driver SQL do `psodbc`: `DbConnection`/`DbCursor`, `connect`/`query`, transações, offload em fibra, `MOD_PSODBC` e finalizers | `vm/drv_db.c` | `a35eba4` |
| 3e | O driver do módulo `request`: HTTP/HTTPS (libhttp.c), o Response e seus métodos, `request_comum`/multipart, WebSocket cliente (`ws_connect`), `METODOS_RESP`/`METODOS_WSCONN`/`MOD_REQUEST` e finalizers | `vm/drv_http.c` | (este commit) |
| 4 | O servidor `jinker`: objetos, CORS, rotas, responses, proxy/uploads, estáticos, loop HTTP/epoll, `MOD_JINKER`, objetos chamáveis, tabelas e finalizers | `vm/jinker.c` | (ver git log) |
| 5 | Tabela/hierarquia de exceções, casamento de `catch`, mensagens de erro de sistema e guarda de quadros do traceback | `vm/vm_excecoes.c` | (este commit) |
| 6a | Fibras/futuros/escalonador async, thread pool de I/O, `fut_resolve`, `fut_espera_resto`, `fib_marca_gc`, `avisa_futures_com_erro` | `vm/vm_async.c` | `33535b24` |
| 6b | Geradores (`novo_gerador`, `ger_aberto_*`, `ger_retoma`, `ger_fecha`, `fecha_donos_*`) | `vm/vm_async.c` | `947b0fb4` |
| 6c | `roda_processo` (fork/exec/poll/waitpid e Windows `CreateProcess`) | `vm/vm_async.c` | `913f787a` |
| 7 | Orquestração do JIT x64 (`JitTrecho`, `g_jit_*`, `jit_ligado`, `jit_compila_proto`, `jit_roda`, `jit_chama`, `jit_solta`) | `vm/vm_jit.c` | `3a625aea` |

Próxima, na ordem do plano (D3): 8 núcleo final.

## O que a Fase 3a leva e o que deixa

- Vai para `drv_qr.c`: `qr_*`, `novo_qrfile`, `novo_qrimage`, `mod_qr_*` e as
  tabelas `METODOS_QRBUILD`, `METODOS_QRIMAGE` e `MOD_QRCODE`.
- Continua em `jinga_vm.c`: a resolução de `alvo.nome` (`TABELAS[]`/
  `TAM_TABELA[]`, que agora aponta para as tabelas do driver por `extern`),
  `ps_qr_met_qrf_bytes`/`ps_qr_met_qrf_save` (declarados no `interno.h` e
  usados por `METODOS_QRFILE` em `jinga_vm.c`), e a entrada `qrcode` na
  tabela de módulos.
- O driver usa do núcleo, pela fronteira: `ps_vm_novo_bytes`,
  `ps_vm_fixa_raiz`, `ps_vm_novo_poolfile`, `ps_vm_valor_para_texto`,
  `ps_vm_nome_do_tipo_valor`, `ps_vm_erro_aridade`, `ps_vm_erro_sistema`,
  `ps_vm_erro_salvar`, `ps_vm_grava_e_fecha`, `ps_vm_junta_caminho`,
  `ps_vm_sem_byte_nulo`, `ps_vm_devolve_texto` e o JSON (`json_escreve`).

`drv_qr.c` não implementa portão dedicado próprio: a cobertura dele é a dos
casos de QR na suíte (`teste/ClangFILES/casos_libs.c`, `casos_crash.c`,
`casos_robustez.c` e `casos_linguagem.c` citam `qrcode`) mais o gate padrão.

## O que a Fase 3b leva e o que deixa
- Vai para `drv_mail.c`: os dois blocos do módulo (`── módulo mail`, com o
  MIME e os métodos de `MailMessage`) e o de `── MailServer`/`── MailReader`
  (SMTP e IMAP offloadados em fibra), os construtores, as tabelas
  `METODOS_MAILSRV`/`METODOS_MAILMSG`/`METODOS_MAILRD` e `MOD_MAIL`, e os
  finalizers `fin_mailsrv`/`fin_mailmsg`/`fin_mailrd`.
- Continua em `jinga_vm.c`: só o que TODO driver deixa — as entradas de
  `TABELAS[]`/`TAM_TABELA[]` (que agora apontam por `extern` para as tabelas
  do driver), a entrada `mail` na tabela de módulos e as linhas de `GC_INFO[]`
  (que apontam para os finalizers do driver). O código do `mail` não fica
  mais um byte no núcleo.
- O driver usa do núcleo, pela fronteira nova: `ps_vm_nova_string`,
  `ps_vm_novo_dict`, `ps_vm_dict_set`, `ps_vm_lista_com_cap`,
  `ps_vm_cresce_lista`, `ps_vm_truthy`, `ps_vm_repr_str_dup`,
  `ps_vm_frase_caminho_texto` e `ps_vm_fib_offload`
  (o último é uma camada fina de uma linha sobre o `fib_offload` `static`,
  que continua com o nome antigo dentro do núcleo — o driver é o único que
  precisava dele de fora; `nova_string`/`novo_dict`/`dict_set`/`cresce_lista`/
  `lista_com_cap`/`val_truthy`/`repr_str_dup` ganharam o nome `ps_vm_*` no
  próprio corpo. Se outro bloco lá na frente precisar deles, já estão na
  fronteira).
- `sb_txt` (constrói texto no `SBuf`) saiu do núcleo, mas o corpo ficou no
  driver: o núcleo já não o usa; quem usa o `sb_bytes` por dentro é o próprio
  `drv_mail.c`.
- Portão específico (`mail_local.pr`, no `e2e_roda.pr`): passou. A suíte
  inteira passou nos dois modos (10.429/10.429 com JIT=1 e JIT=0) e o
  `make check-asan` está verde.

## O que a Fase 3c leva e o que deixa

- Vai para `drv_mongo.c`: o bloco `── psodbc: MongoDB` inteiro —
  `novo_mongoconn`, a ponte JSON (`mongo_json_de_valor`, `mongo_json_para_lista`),
  o offload em fibra (`MgFindOff` e companhia), `mongo_inteiro_opcional`,
  `mongo_faz_find` e os `met_mcol_*`/`met_mconn_*`, `mongo_connect`,
  as tabelas `METODOS_MONGOCONN`/`METODOS_MONGOCOL` e os finalizers
  `fin_mongoconn`/`fin_mongocol` (agora `ps_mongo_fin_*`).
- Continua em `jinga_vm.c`: a linha do `mod_db_connect` que reconhece
  `mongo://` (chama `ps_mongo_connect` de lá), as entradas de
  `TABELAS[]`/`TAM_TABELA[]` e as linhas de `GC_INFO[]`. O código do mongo não
  fica mais no núcleo.
- Fronteira nova: `ps_mongo_connect`, `ps_mongo_fin_conn`,
  `ps_mongo_fin_col`, `METODOS_MONGOCONN[2]`, `METODOS_MONGOCOL[7]` e, entre
  as funções do núcleo, `ps_vm_dict_del` e `ps_vm_json_parse_texto`
  (o `mod_json_parse` do módulo `json` ganhou o nome da fronteira: o driver o
  chama para ler o JSON que vem do servidor).
- Portão específico: `mongo_roda.pr` EXIGE um `mongod` em 127.0.0.1:27017, que
  não existe nesta máquina — o caso PULA (o mesmo caminho de antes da extração).
  No lugar dele rodei o caminho sem servidor: `psodbc.connect(driver="mongo",
  port=27099)` falha na conexão, e `c.collection("x").find()` num handle que
  não abriu devolve `DatabaseError` — igual nos dois modos (JIT=1 e JIT=0).

## O que a Fase 3d leva e o que deixa
- Vai para `drv_db.c`: o bloco `── módulo psodbc (db)` inteiro — `DB_ALIAS`,
  `db_resolve_driver`, `novo_dbconn`, `db_cel_valor`, `db_linha_dict`,
  `novo_dbcursor`, `db_params_txt`, os offloads (`DbExecArgs`/`db_exec_offload`,
  `DbConnArgs`/`db_conn_offload`), `DbCursor` (`execute`, `fetchall`,
  `fetchone`, `fetchmany`, `close`), `DbConnection` (`cursor`, `commit`,
  `close`), `connect`/`query`, as tabelas `METODOS_DBCONN`/`METODOS_DBCUR` e
  `MOD_PSODBC`, e os finalizers `ps_db_fin_conn`/`ps_db_fin_cur`.
- Continua em `jinga_vm.c`: a entrada `psodbc` na tabela de módulos, as
  entradas de `TABELAS[]`/`TAM_TABELA[]` e as linhas de `GC_INFO[]` — todos
  por `extern` para o driver. O `db.connect` com `mongo://` continua chamando
  `ps_mongo_connect` de `drv_mongo.c` (que agora mora dentro do `mod_db_connect`
  do driver db).
- Fronteira nova: `METODOS_DBCONN[3]`, `METODOS_DBCUR[5]`, `MOD_PSODBC[2]`,
  `ps_db_fin_conn`, `ps_db_fin_cur` e os helpers do núcleo que o driver usa
  (e que o módulo `sqlite3` também): `ps_vm_minusculo`, `ps_vm_fib_espera_ms`,
  `ps_vm_db_sql_sem_nul`, `ps_vm_sql_palavra`, `ps_vm_sql_eh_dml`.
- Portão específico: `psodbc.connect("sqlite", base=":memory:")` com
  create/insert/commit/select/fetchall e os caminhos de erro (arquivo em
  diretório inexistente → `DatabaseError`; driver desconhecido → `TypeError`)
  iguais ao de antes. A suíte passou nos dois modos (10.435/10.435, JIT=1 e
  JIT=0) e os portões do `make check` rodados aqui (unidade, metadata,
  aridades, asserções, duplicados, audita_doc, cobertura, barra) estão iguais
  ao baseline.

## O que a Fase 3e leva e o que deixa
- Vai para `drv_http.c`: o bloco `── módulo request` inteiro — `req_ua`/
  `req_accept`, `resp_filename`, `resp_corpo`, `met_resp_*` (`text`, `decode`,
  `content_type`, `get`, `get_json`, `json`, `save`), `monta_response`,
  `ReqOffload`/`req_http_offload`, `request_comum` (headers, corpo JSON/str/bytes,
  multipart `fields=`/`file=`, spool `save=`/`tmpfile()` — o contrato da PR #12),
  `mod_req_get/post/put/patch/delete/head/ws_connect`, o WebSocket cliente
  (`ws_recv_off`, `ws_drena`, `ws_send_off`, `met_ws_send/on_message/close`,
  `ws_conn_offload`), as tabelas `METODOS_RESP`/`METODOS_WSCONN`/`MOD_REQUEST`
  e os finalizers `ps_http_fin_response`/`ps_http_fin_wsconn`.
- Continua em `jinga_vm.c`: a entrada `request` em `MODULOS[]`, as entradas de
  `TABELAS[]`/`TAM_TABELA[]` (por `extern`), o GET_MEMBER dos campos do
  Response (`status`, `status_code`, `headers`, `url`, `content`, `text`,
  `size`, `ok`, `filename`), o `sai_agora` (que fecha os corpos do motor) e o
  `sleep` que drena os WS vivos.
- Fronteira nova: `METODOS_RESP[6]`, `METODOS_WSCONN[3]`, `MOD_REQUEST[7]`,
  `ps_http_fin_response`, `ps_http_fin_wsconn`, `ps_http_ws_drena`,
  `ps_http_resp_corpo`, `ps_http_resp_text`, `ps_http_resp_filename` e os
  helpers do núcleo que o driver usa (nomes `ps_vm_*`, corpo ainda em
  `jinga_vm.c`): `ps_vm_dict_get`, `ps_vm_chama_valor_modo`, `ps_vm_jk_str_val`,
  `ps_vm_caminho_abs`, `ps_vm_cria_pais`, `ps_vm_copia_ou_erro`,
  `ps_vm_copia_arquivo`.
- Portão específico: os caminhos de erro do request sem servidor
  (`http://127.0.0.1:1/x` → `NetworkError`; `request.get(7)` → `TypeError`) e
  o `--metadata` com `request` iguais ao de antes; a suíte passou nos dois modos
  (10.435/10.435, JIT=1 e JIT=0) e o gate padrão (ASan + depurador) deu PASS.

## O que a Fase 4 leva e o que deixa
- Vai para `jinker.c`: os objetos do módulo, CORS e singletons, rotas e
  registradores, `JinkerResponse`, proxy da requisição, uploads, construtor,
  arquivos estáticos, `jk_serve_uma`, o loop HTTP/epoll, `MOD_JINKER`, os objetos
  chamáveis (`app`/`cors`), as tabelas `METODOS_JINKER`/`JCORS`/`JREG`/`JRESP`/
  `JPROXY`/`JUPLOAD` e os sete finalizers `ps_jk_fin_*`.
- Continua em `jinga_vm.c`: `ps_vm_jk_str_val` (já era fronteira de
  `drv_http.c`), o pool de fibras, futures, thread pool e o escalonador async
  (Fase 6), os tracers do GC, `TABELAS[]`/`TAM_TABELA[]`, `GC_INFO[]`,
  `MODULOS[]`, o despacho de campos e o metadata.
- Fronteira nova: `PSFuturo`, `Fiber` e `JkChamavel` compartilhados no header;
  `ps_vm_fibs`/`ps_vm_nfibs`/`ps_vm_jk_epfd` com definição única no núcleo;
  `ps_vm_fib_pega_jinker`, `ps_vm_fib_resume`, `ps_vm_fib_libera` e o reset fino
  `ps_vm_fib_pool_reset_apos_fork`; `ps_jk_serve_uma`, `ps_jk_req_corrente`,
  `ps_jk_met_jresp_status` e `ps_jk_chamavel_*`; os helpers `ps_vm_*` que o
  driver usa. `TABELAS[]` e `TAM_TABELA[]` mantêm exatamente os mesmos índices.
- `vm/jinga_vm.c`: 28.863 → 25.864 linhas; `vm/jinker.c`: 3.030 linhas.
- Gate funcional no codespace `poolscript-fase4-benchmark-g4jj5rgpp7x5hq46`
  (Linux x86-64, 4 vCPUs/16 GB): **GATE PASS** — `make pool` sem warnings,
  10.435/10.435 com JIT=1 e JIT=0, `make check-asan` e depurador. Unidade local:
  249/249. O `--metadata` ficou byte a byte igual ao baseline; `audita_doc`,
  cobertura e barra passaram; `make check-e2e E2E=jinker` deu `e2e: ok`.
- Portão específico `jinker_roda.pr`: **218/218 verdes**. As 3 falhas
  pré-existentes (215/218) eram quebra de caminho da mudança dos testes para
  `teste/jingaFILES/`: o fixture do alvo ainda criava `teste/static` e lia
  `teste/jinker_tipos.txt`, mas o `/static/` fixo é servido ao lado do `.pr`
  (`teste/jingaFILES/static/`) e o `teste/jinker_tipos.txt` tinha sido apagado
  em `7d16592`. Consertado em commit próprio: alvo, driver e `.gitignore`
  apontam para `teste/jingaFILES/static`; o fixture `teste/jinker_tipos.txt`
  (222 linhas, tabela do `mimetypes` do Python 3.15) foi restaurado de
  `e558dab6`.
- Benchmark (medição física; cada máquina dá o seu número):
  - No codespace `poolscript-fase4-benchmark-g4jj5rgpp7x5hq46` (Linux
    x86-64, 4 vCPUs/16 GB): baseline 44.820 rps, Fase 4 45.098 rps
    (+0,62%, dentro de ±2%). A referência de 59.682 rps da PR #13 foi
    medida em outra máquina (8 threads, cliente C keep-alive); rps absoluto
    depende de CPU/RAM e não atravessa máquinas. O A/B na mesma máquina é o
    que mede regressão: nesse codespace a Fase 4 não regrediu.
  - Cliente refeito (`/tmp/opencode/jk_bench.c`): sem alocação no caminho
    quente (buffer e histograma alocados uma vez por thread; cabeçalho lido
    no próprio buffer, sem `malloc`/`sscanf`/`strstr` por resposta; barreira
    em vez de spin). A saída traz P50/P99/P99.9, CPU e RSS do cliente. O
    script `/tmp/opencode/mede_jk.sh` roda em qualquer máquina e mostra o
    número e o ambiente; `--relativo` usa `min(8, ncpu-1)` threads e fixa
    servidor/cliente em CPUs separadas. Medido localmente: cliente ~1,5 MB de
    RSS e ~0,3 core; servidor ~5,9 MB.
  - A/B local (ARM64, 8 CPUs, 7 threads, relativo): baseline 1480/742/610
    rps (mediana 742) e Fase 4 978/677/803 rps (mediana 803), com o P50 do
    mesmo processo subindo de 3,6 ms para 9,9 ms. É o número físico dessa
    máquina, com alta variância; o gate D4 é o A/B na mesma máquina, não a
    comparação de rps absoluto entre máquinas diferentes.
## O que a Fase 5 leva e o que deixa
- Vai para `vm/vm_excecoes.c`: a hierarquia/família de exceções (`ExcLinha`,
  `EXCECOES[33]`, `N_EXCECOES` no header), `tipo_eh_excecao`,
  `excecao_indice`, `excecao_pai`, `excecao_eh`, `ps_excecao_eh`,
  `tipo_do_errno`, `ps_vm_frase_caminho_texto`, `ps_vm_sem_byte_nulo`,
  `ps_vm_erro_sistema`, `ps_vm_erro_salvar`; o guarda de quadros do traceback
  (`tb_dentro_marca`, `tb_dentro_poe`, `tb_guarda_pego`, `tb_marca_relancado`,
  `relanca_marca`, `tb_dentro_consume`); `exc_sem_msg` e `engole_avisa`.
- Continua em `jinga_vm.c` (D1): o dispatch (`SETUP_TRY`/`POP_TRY`/`RAISE`/
  `RERAISE`/`ENGOLE`), `erro_runtime`, `tipo_nome` (genérico, lê `EXCECOES[]`),
  `msg_do_pego`, `BERRO`, `#define CAMINHO_SEM_NUL` e o suporte de
  geradores/finally (`ger_*`, `ger_aberto_*`, `fecha_donos_*`,
  `fecha_geradores_no_fim`) até a Fase 6. `ps_gancho_quadro` fica definido no
  núcleo e é declarado em `vm/ps_vm.h` para o TU novo.
- Fronteira: `typedef ExcLinha`, `extern const ExcLinha EXCECOES[33]`,
  `N_EXCECOES` e os protótipos `ps_vm_tipo_eh_excecao`, `ps_vm_excecao_indice`,
  `ps_vm_excecao_eh`, `ps_vm_exc_sem_msg`, `ps_vm_tb_dentro_marca`,
  `ps_vm_tb_dentro_poe`, `ps_vm_tb_guarda_pego`, `ps_vm_relanca_marca`,
  `ps_vm_tb_dentro_consome`, `ps_vm_engole_avisa` no `jinga_vm_interno.h`;
  `ps_excecao_eh` mantém o nome público de `ps_retornos.h`. `tipo_nome` ganhou
  `__attribute__((noinline))` para o GCC não emitir falso `-Warray-bounds` ao
  inlinar o teste de exceção agora externo.
- `vm/jinga_vm.c`: 25.892 → 25.527 linhas (medido com `wc -l`; a extração
  tirou 378 e os aliases da fronteira somaram 13);
  `vm/vm_excecoes.c`: 390 linhas. O baseline do `make check` na branch tinha 3
  exemplos de doc quebrados (pré-existentes, commit `9c148fe` separado):
  `QRPoolFile/save`, `PoolFile/decode` e `PoolFile/writelines`.
- Portão específico: bloco de exceções do diferencial (1813/1813 em JIT=1 e
  JIT=0), casos nomeados de exceção em linguagem (13/13 nos dois modos), os 6
  casos mínimos de `notas/DIAGNOSTICO-EXCECOES-2026-12-08.md` iguais em JIT=1
  e JIT=0 (inclusive `raise IndexError` com mensagem não vazia, `IOError`
  dentro de função com traceback completo sem truncar, `TypeError` de exceção
  como valor, `catch` tipado/família) e traceback completo atravessando
  `finally`/`using`. Gate padrão (`scripts/verifica_extracao.sh`) verde;
  `jinker_roda.pr` 218/218.
- O `make check` completo rodou no codespace (4 vCPUs/16 GB): suíte nos dois
  modos, P1 (exemplos), P2 (checador × motor) e P3 (editor) verdes. O P4
  (`confere_gramatica.pr`) tinha 121 divergências de gramática, e a main
  `168f537` reproduzia as mesmas 121 com a mesma semente e os mesmos 10.435
  casos — pré-existente, fora desta fase. O P4 foi fechado depois na branch
  `obra/gramatica-p4` (PR #18, merge `0257e20`; ver a seção P4 abaixo). No
  desktop local (4 CPUs sob carga) o P1 também acusou timeouts aleatórios de
  10 s em páginas que passam isoladas; no codespace o P1 inteiro passou.
- Correções separadas do movimento, exigidas por esses portões: `9c148fe` (3
  exemplos), `8a1abc3` (`date.monotonic` sem depender de scheduling),
  `9435655` (`request` sem `save=` usa TMPDIR quando o `tmpfile()` de `/tmp`
  falha no sandbox read-only; o defeito já existia na main e derrubava os 41
  membros servidos do P2) e `0a4295e` (`PoolFile.readline` binário declara
  `byte`, fechando o completion do P3).

## O que a Fase 6 leva e o que deixa

- **6a — fibras/futuros/escalonador** (`33535b24`): o pool dinâmico de fibras
  (`FIB_STACK`/`FIB_LOCALS`/`FIB_FRAMES`, pilhas com guarda, vetores sob ASan),
  os transportes de gerador e do principal, `fib_trampolim`, o future e a
  criação/retomada/liberação de fibras, o thread pool de I/O (`PoolJob`),
  `fib_offload`/`ps_vm_fib_offload`, `ps_vm_fib_espera_ms`, `sched_roda`,
  `async_roda_ate`, `fut_resolve`, `fut_passa_traceback`, `fib_marca_gc`,
  `avisa_futures_com_erro` e `fut_espera_resto`. `ps_vm_fibs`, `ps_vm_nfibs` e
  `ps_vm_jk_epfd` passam a ter definição única neste TU. `g_futs_erro`/`g_nfuts_erro`
  também migram para o TU novo.
- **6b — geradores** (`947b0fb4`): `novo_gerador`, `ger_aberto_poe/tira`,
  `ger_retoma`, `ger_fecha`, `fecha_donos_na_faixa` e `fecha_donos_ao_sair`.
  `ger_aberto_tira` atravessa a fronteira porque o orquestrador
  `fecha_geradores_no_fim` continua no núcleo.
- **6c — processo** (`913f787a`): `proc_nao_disparou`, `devolve_saida`,
  `checa_exec_erro`, `DrenaProc`/`EsperaProc` e as duas variantes de
  `roda_processo` (Linux `fork`/`exec`/`poll`/`waitpid`; Windows
  `CreateProcess` e drenagem por thread). `proc_filho_limpa` fica no núcleo,
  também usado por `os_run_dispara` e pelo processo vivo, e atravessa como
  `ps_vm_proc_filho_limpa`.
- Continua em `jinga_vm.c`: o dispatch (`ITER_NEXT`, `ITER_DONO`, `DONO_SAI`,
  `AWAIT`), `chamada_sem_frame`, `nativa_gather`, `nativa_sleep`/
  `dorme_principal`, `fecha_geradores_no_fim`, `sai_agora`, `vm_executa_base`,
  `executa_alvo_c`, os tracers/finalizers do GC e o processo vivo.
- Fronteira nova no `jinga_vm_interno.h`: `ps_vm_fib_marca_gc`,
  `ps_vm_fib_pool_solta`, `ps_vm_fib_e_de_rota`, `ps_vm_fib_pega_async`,
  `ps_vm_fib_async_vivas`, `ps_vm_sched_roda`, `ps_vm_fut_resolve`,
  `ps_vm_fut_passa_traceback`, `ps_vm_fut_espera_resto`,
  `ps_vm_avisa_futures_com_erro`, `ps_vm_novo_gerador`, `ps_vm_ger_retoma`,
  `ps_vm_ger_fecha`, `ps_vm_ger_aberto_tira`, `ps_vm_fecha_donos_na_faixa`,
  `ps_vm_fecha_donos_ao_sair`, `ps_vm_roda_processo`,
  `ps_vm_proc_filho_limpa`; do núcleo para o TU novo,
  `ps_vm_executa_alvo_c`, `ps_vm_executa_base` (camada fina sobre o laço
  `static`), `ps_vm_sai_agora`, `ps_vm_marca_obj` e `ps_vm_marca_valor`.
  `ps_vm_fib_volta_ctx` ficou `static inline __attribute__((always_inline))`
  no header (`e8dccf85`), para o `sleep` do núcleo ceder pela mesma volta sem
  criar chamada no caminho quente.
- Linhas: `vm/jinga_vm.c` 25.710 → 24.172; `vm/vm_async.c` 1.628;
  `vm/jinga_vm_interno.h` 1.719 → 1.767. O `Makefile` ganha `vm_async.c` em
  `FONTES`.
- Portão específico: `diferencial` 1815/1815 em `JINGA_JIT=1` e `JINGA_JIT=0`
  após cada subfase; smoke de `gather`/`yield`/`finally` e de
  `os.cmd`/`os.run`; `unidade` 249/249; `--metadata` idêntico ao binário
  anterior. Todos os binários exigidos pelo `AGENTS.md` recompilados
  localmente (`pool`, `testar`, `unidade`, `pool-asan`, `pool-debug`,
  `pool-fuzz`, `pool-oom`, rc=0).
- Gate completo no codespace novo `poolscript-fase6-v699grx5wx5xh6ww6`
  (Linux x86-64, 4 vCPUs/16 GB), commit `e8dccf85` (código idêntico ao HEAD
  `6fa23ff0`, que só acrescenta docs): `PASS make pool`, suíte 10442/10442 em
  JIT=1 e JIT=0 com contagem igual, `PASS make check-asan`, `PASS depurador
  (pool --debug)`: **GATE PASS** (rc=0).
- `make check ANALISA_MB=6000` completo no mesmo codespace em `6fa23ff0`:
  **rc=0** — suíte 10442/10442 em JIT=1 e JIT=0, unidade 249/249,
  `audita_doc` 274/274, `confere_cobertura_doc` 522/522 (385 com página),
  `//` na doc, `cobre_stdlib` 109, `audita_c`, `audita_exemplos_doc`, P1
  (blocos com `saida`/`erro`), P2 (553 membros, 8072 chamadas), P3
  (`confere_editor`: 1478 blocos, 11812 hovers, 3092 completions, 770 s),
  P4 gramática (10.363 aceitos / 333 recusados iguais, 120/120 regras),
  P4 suíte (10.405 conferidos de 10.442) e P4 programas gerados (150/150,
  120/120 regras), `fuzz_replay` (nada a replayar), depurador (26
  checagens), `leis` (24.900), `cli/jpkg` 377, `sockets` 29, `jinker` 218,
  exemplos (17 rodaram, 3 propostas), LSP 292 (4 pulos), realce ok,
  `analisa` (`-fanalyzer`: nada nos analisados; `vm/ps_compiler.c` não
  terminou no teto de 6.000 MB; `vm/jinga_vm.c` fica fora por padrão),
  `avisos` extra nenhum, `check-debug` 10442/10442 e `check-e2e-local` ok.
  Pulam por ambiente: mongo (sem `mongod`), Neovim (sem `nvim`) e IntelliJ
  (sem IDEA). O codespace precisou de `libmariadb-dev libmongoc-dev
  libpq-dev libsqlite3-dev libssl-dev libpng-dev zlib1g-dev libzstd-dev
  libgmp-dev`, de `npm ci --omit=dev` em `editor/vscode` (para o P3) e do
  comando `jinga` no PATH (para o P1).
- Correções separadas do movimento: `c34cd20f` adiciona a página
  `docs/objetos-internos/RequestProxy/query/query.md` (título
  `RequestProxy.query(key=Null)`), que faltava desde `00a7e977` na main; o
  `audita_doc.pr` acusava `RequestProxy.query` sem página (item doc-23).
  `6fa23ff0` corrige o exemplo de `docs/sys/stdin/stdin.md` (adicionado em
  `d77f932c`): `str Linha = sys.stdin.readline()` falhava no P1 quando o
  stdin vinha vazio/EOF; o bloco agora usa `Linha` sem tipo e ganhou um
  bloco `entrada`. Ambos são doc-only, fora dos commits de movimento; depois
  deles os portões de doc (`audita_doc`, `confere_cobertura_doc`,
  `audita_exemplos_doc`, `conserta_barra_doc --portao` e o P1 das três
  páginas afetadas) saem 0.

## O que a Fase 7 leva e o que deixa

- Vai para `vm/vm_jit.c` (289 linhas): a orquestração do JIT x86-64 que
  morava no fim de `vm/ps_jit_x64.h` — `JitTrecho`, `g_jit_ativo`/`g_jit_log`/
  `g_jit_falha`, `jit_ligado`, `jit_compila_proto`, `jit_roda`, `jit_chama` e
  `jit_solta`. O TU novo repete o guard do núcleo (`PS_GOTO` +
  `__x86_64__` + `!PS_SEM_JIT`), pega o enum `OP_*` de `ps_opcodes.def` e
  inclui `ps_jit_x64.h` só para o codegen.
- Continua em `ps_jit_x64.h` (756 → 498 linhas): o codificador x86-64 e os
  gabaritos por opcode (`JitBuf`, `JitGen`, `jb_*`, `x_*`, `jg_*`), mais
  `JIT_ILHA`/`JIT_RET`/`JitFn` e a declaração antecipada de `jit_chama`.
- Continua em `jinga_vm.c`: o dispatch (`PS_JIT`, `TAB_UMA`, `L_uma`,
  `JIT_TENTA`), a chamada de `jit_roda` na fronteira de frame e o
  `jit_solta` no `libera_vm`; sai o `#include "ps_jit_x64.h"`.
- Fronteira nova no `vm/jinga_vm_interno.h`: `JitCtx` (usado pelo `L_uma` do
  núcleo e pelo nativo) e os protótipos `ps_vm_jit_compila_proto`,
  `ps_vm_jit_roda` e `ps_vm_jit_solta`; `checa_param_tipos` (chamada pelo
  `jit_chama` e pelo interpretador) perde o `static` e vira
  `ps_vm_checa_param_tipos`. No núcleo os nomes curtos viram `#define` para
  `ps_vm_*`.
- Linhas: `vm/jinga_vm.c` 24.172 → 24.180; `vm/ps_jit_x64.h` 756 → 498;
  `vm/vm_jit.c` 289; `vm/jinga_vm_interno.h` 1.767 → 1.788. O `Makefile`
  ganha `vm_jit.c` em `FONTES`. (A ponte já vivia no header, não no núcleo;
  por isso `jinga_vm.c` sobe 8 linhas de aliases/comentários e fica ~180
  acima do alvo revisado de ~≤24.000.)
- Portão específico: `diferencial` 1815/1815 em `JINGA_JIT=1` e `JINGA_JIT=0`
  (local), `unidade` 249/249, `make avisos` sem achado extra, `--metadata`
  idêntico byte a byte ao binário anterior e smoke JIT (`JINGA_JIT_LOG=1`
  compila `<module>`/`fib`; `JINGA_JIT=0` e `JINGA_JIT_FALHA=1` dão a mesma
  saída). Todos os bins recompilados localmente (`make pool testar unidade
  pool-asan pool-debug pool-fuzz pool-oom`, rc=0; `pool-debug` mantém os dois
  `-Wformat-truncation` pré-existentes em GCC 16).
- Bench JIT A/B na mesma máquina (D6), 10 rodadas alternadas, mínimo/mediana
  em ms — local (`pool.antes` × Fase 7): `aritmetica` 37/37.0 × 36/38.5,
  `fib` 27/29.5 × 28/31.5, `fib_int` 49/53.5 × 46/54.0, `laco_tipado`
  34/37.5 × 34/37.5; codespace (baseline `8f79eee7` × `3a625aea`):
  `aritmetica` 41/41.0 × 41/41.0, `fib` 24/24.0 × 24/24.0, `fib_int`
  43/44.0 × 42/45.5 (40 rodadas de confirmação: 43/43.0 × 42/43.0),
  `laco_tipado` 31/31.0 × 31/31.0 — tudo dentro do ruído, sem deriva
  consistente (a mediana do `fib_int` em 10 rodadas igualou em 40).
- Gate completo no codespace `poolscript-fase6-v699grx5wx5xh6ww6` (Linux
  x86-64, 4 vCPUs/16 GB), commit `3a625aea`: `PASS make pool`, suíte
  10442/10442 em JIT=1 e JIT=0 (contagem igual), `PASS make check-asan`,
  `PASS depurador (pool --debug)`: **GATE PASS** (rc=0).
- `make check ANALISA_MB=6000` completo no mesmo codespace em `3a625aea`:
  **rc=0** — suíte 10442/10442 em JIT=1 e JIT=0, unidade 249/249,
  `audita_doc` 274/274, `confere_cobertura_doc` 522/522 (385 com página),
  `//` na doc, `cobre_stdlib` 109, `audita_c`, `audita_exemplos_doc`, P1
  (blocos com `saida`/`erro`), P2 (553 membros, 8072 chamadas), P3
  (`confere_editor`: 1478 blocos, 11812 hovers, 3092 completions, 772 s),
  P4 gramática (10.363 aceitos / 333 recusados iguais, 120/120 regras),
  P4 suíte (10.405 conferidos de 10.442) e P4 programas gerados (150/150,
  120/120 regras), `fuzz_replay` (nada a replayar), depurador (26
  checagens), `leis` (24.900), `cli/jpkg` 377, `sockets` 29, `jinker` 218,
  exemplos (17 rodaram, 3 propostas), LSP 292 (4 pulos), realce ok,
  `analisa` (`-fanalyzer`: nada nos analisados; `vm/ps_compiler.c` não
  terminou no teto de 6.000 MB; `vm/jinga_vm.c` fica fora por padrão),
  `avisos` extra nenhum, `check-debug` 10442/10442 e `check-e2e-local` ok.
  Pulam por ambiente: mongo (sem `mongod`), Neovim (sem `nvim`) e IntelliJ
  (sem IDEA).

## P4 — a gramática contra o parser (fechado em 2026-12-22)

- A branch `obra/gramatica-p4` (PR #18, merge `0257e20`) fechou as 121
  divergências que a Fase 5 tinha encontrado. A doc `docs/linguagem/gramatica.md`
  passou a descrever o parser como ele é: `KW` sem `object`, tabelas alinhadas a
  `ps_tipos.def`, `count` 25/11, campo `model`, variádicos `*tup args`,
  `tup *args`, `**dict kw` e `dict **kw`, `Null` fora do retorno e `void` em
  `to`. O gerador de variádicos tipados (`f4fa071`) e os exemplos (`d60a725`)
  acompanharam; `41d0925` restaurou `instalar.sh`/`instalar.ps1` e o migrador
  em `bin/../scripts`; `5aface3` fez o bundle aceitar `pool` na raiz;
  `aff3d3f` corrigiu OOM/rotas no analisador e no mail.
- O último achado do gate foi um `-Wshadow` pré-existente: o `primeiro` local
  de `tipos_apelidos` sombreava o `primeiro` de `ps_metadata_json`. O interno
  virou `primeiro_ap` em `533f48e`, sem mudar a saída.
- Gate no codespace (x86-64, 4 vCPUs/16 GB) no HEAD `533f48e`: `make pool` sem
  warnings; `make check ANALISA_MB=6000` completo, com a suíte 10.435/10.435 em
  JIT=1 e JIT=0, P1–P4, `analisa`, `avisos`, `check-debug` e `check-e2e-local`;
  `make check-asan` limpo e o depurador verde.

## Memória do compilador incremental (correção separada da Fase 4)

- A causa do primeiro pico não foi o cliente do benchmark nem a máquina:
  `poda()` copiava para a arena `keep` o statement de topo inteiro (inclusive
  RHS e blocos) só porque `tp_pre_stmt` lia esses nós depois da coleta. O
  commit `0728bdf0` criou `poda_topo()`: statements executáveis comuns não
  ficam retidos; a passada de tipos relê o fonte em uma terceira leitura
  incremental e passageira (`ps_compila_com` continua no caminho da AST
  inteira).
- Medição local ARM64 com `/tmp/opencode/mede_rss` (pico de RSS, `wait4`), no
  `0728bdf0`: 100 mil linhas `x = x + 1` 89.908 → 14.596 KB; 1.000.001 linhas
  `x = x + 1` 861.572 → 110.948 KB (`--check`: 111.020 KB); 1 milhão de
  variáveis de nomes distintos 653.284 KB ao rodar e 653.112 KB no `--check`.
  O stress artificial de 1 milhão de functs de uma linha continuava em
  1.280.796 KB ao rodar / 1.247.060 KB no `--check` — pendência registrada.
- Em 2026-12-20 a pendência foi fechada na branch
  `obra/vm-memoria-assinaturas` sem tocar sintaxe nem semântica da linguagem:
  o bytecode/erros saem iguais ao baseline (conferido por diff de `--check` e
  `--bytecode` em 114 arquivos `.pr`, 228 comparações, `EQ PASS 228`).
- O que mudou no compilador (cada item com a alocação que sai):
  - **assinatura compacta de funct de topo** (`PSFuncSig` 40 B + `PSParamSig`
    16 B + 2 flags por parâmetro + textos, num único pedido à arena `keep`):
    no lugar do `PSNode` de 160 B, do nome em outro pedido, do vetor de
    parâmetros, do gêmeo da poda (`gemeos`, 16 B por capacidade) e do ponteiro
    em `programa->lista` (8 B); vale para pública, private e decorada, com
    `is_private`/`decorado` na própria assinatura. `poda_assina_funct` e
    `poda_topo` fazem a compactação; `poda_tem_yield` reproduz a travessia de
    `colhe_fatos` e `tp_ret_sig` reproduz `tp_ret_decl`; tipos canônicos
    apontam para o literal da tabela (não copiam); tipos aninhados no corpo
    continuam colhidos por `colhe_tipos_aninhados`. As duas passadas, o
    cache de módulos (`PSModuloAst.func_sigs`) e o checador tipam pela
    assinatura (`func_sig_de`, `modulo_sig`, `tp_ret_sig`, `tp_confere_args_core`,
    `tp_confere_args_sig`, `tp_grava_import`, `tp_confere_membro`,
    `tp_confere_chamada`, `modulo_privado` com linha/coluna da assinatura).
  - **`PSConst` 40 → 16 B**: `kind` + união `{int64, double, char*}`; o texto
    de string/bigint/bytes leva o tamanho num prefixo de 4 bytes
    (`ps_const_str_novo/slen/free`), sem diminuir a precisão nem mudar o
    bytecode. São 2–3 constantes pequenas por funct no stress.
  - **`SimInfo` 88 → 48 B**: ponteiros agrupados primeiro; `decl_rotulo`
    virou código `unsigned char`; os pares de import nativo e `.pr` dividem
    uma união marcada por `mod_tipo`; a entrada de `topo` deixou de ter um
    ponteiro `nome` separado. Eram dois vetores de ~1 milhão de entradas
    (`topo` e `mod_sim`).
  - **`PSProto` 168 → 152 B e `Proto` da VM 216 → 184 B**: campos agrupados
    por tamanho, flags `int` → `uint8`, `nparams`/`ndefaults` → `uint16`;
    o `Proto` da VM é alocado inteiro (1 milhão de entradas) na execução.
  - **um bloco por proto** (`proto_coalesce`/`proto_encolhe`): protos até
    64 KiB (todas as functs; o `<module>` gigante fica no caminho antigo)
    juntam num só `malloc` código, linhas, colunas, constantes com prefixo,
    nome, nomes/tipos de parâmetros (tipos canônicos apontam para a tabela),
    tabela do debugger e upvalues — antes eram 5–9 `malloc` por funct
    (cabeçalho/arredondamento do alocador). `PSProto.bloco` e `Proto.bloco`
    registram o dono; `ps_compila_free`/`libera_vm` soltam o bloco uma vez
    (o vetor `Value` de constantes da VM continua separado).
  - **textos e índices sem cópia repetida**: `ligados_mod_raso` (lista +
    cópia de cada nome + hash) virou uma flag por posição de `ligados_mod`;
    `topo` reusa os nomes de `ligados_mod` com um vetor paralelo de índice
    (remove `ix_topo` e o `strdup` de todo nome); textos de `ligados_mod` e
    `globais` moram em `PSArena` própria; a VM assume a arena de `globais`
    e `nomes_globais` aponta para ela (sem `strdup` por global);
    `calcula_exportados` transfere a posse de `mod_criados`/`globais_gravados`
    em vez de copiar; `tp_topo_poe` reusa o nome dono; `ps_pilha_max_do_codigo`
    usa fila dinâmica começando em `n+1` inteiros em vez de `9*n+1`.
    `ast_cache_solta`/`estrela_modulo_de_em` movem e soltam o vetor
    `func_sigs` do cache de módulos.
- **Matriz de pico de RSS** (`/tmp/opencode/mede_rss`, `wait4`, KiB; codespace
  x86-64 `poolscript-fase4-benchmark-g4jj5rgpp7x5hq46`, 4 vCPUs/16 GB). "Antes"
  é `d485a271` (`/tmp/pool_base4/bin/pool`); "depois" é a branch final
  (`/workspaces/poolscript/bin/pool`), mesma máquina e mesmo medidor:

  | fonte | linhas | antes `--check` | depois `--check` | antes rodar | depois rodar |
  |---|---:|---:|---:|---:|---:|
  | 100 mil functs `funct f_i(){ return i }` | 100.000 | 135.300 | 76.840 | 141.932 | 76.752 |
  | 1 milhão de functs `funct f_i(){ return i }` | 1.000.000 | 1.260.068 | 696.552 | 1.282.768 | 700.812 |
  | 1 milhão de functs `private funct f_i(){ return i }` | 1.000.000 | 1.307.396 | 763.164 | 1.307.612 | 767.908 |
  | 1 milhão de functs com `int a, str b = "x"` | 1.000.000 | 2.243.036 | 943.476 | 2.249.640 | 963.840 |
  | 1 milhão de variáveis `v_i = i` | 1.000.000 | 654.280 | 391.784 | 654.164 | 391.784 |
  | 1 milhão de strings `v_i = "s_i"` | 1.000.000 | 688.276 | 425.600 | 688.252 | 426.052 |
  | 1.000.001 linhas `x = x + 1` | 1.000.001 | 112.220 | 112.348 | 502.608 | 502.724 |

  Todos os seis casos com 1.000.000 de linhas ficaram abaixo de 1.000.000 KiB
  (o maior, 963.840 KiB, é o de functs com parâmetros ao rodar — queda de
  57,2% contra o baseline; 1 milhão de functs simples caiu 45,4%). A matriz é
  de formas lineares reais; não é teorema para fonte com payloads gigantes
  (ex.: strings de tamanho arbitrário).
- **Verificação funcional** (codespace x86-64): `scripts/verifica_extracao.sh`
  completo = **GATE PASS** — `make pool` sem warnings, 10.435/10.435 em
  JIT=1 e JIT=0 com contagens iguais, `make check-asan` (ASan/UBSan/LSan) e
  depurador (`pool --debug`). `make check` também rodou os dois modos
  10.435/10.435, unidade 249/249, metadata/aridades (548 medidos)/
  asserções/duplicados, `audita_doc` (271/271 páginas), cobertura (517/517),
  barra; parou depois em `confere_saida_doc.pr` na página `readline.md`
  (exemplo `.decode()` em `str`), defeito pré-existente da tabela de tipos
  medida do motor — **corrigido depois**: `PoolFile.readline` devolve
  `byte|str` (binário vs texto) e a página estava certa; `scripts/mede_retornos.pr`
  só media o modo texto, então ganhou amostra binária e
  `vm/retornos_medidos.inc` foi regerado (`PoolFile.readline = str|byte`).
  `scripts/audita_doc.pr`, `confere_cobertura_doc.pr` e
  `conserta_barra_doc.pr --portao` rodados separados: verdes. Diff de
  compilador baseline × final: `EQ PASS 228 comparações` (`--check` e
  `--bytecode` em 114 `.pr` de `teste/jingaFILES`, `examples` e `scripts`).
- Gate D4 de performance: A/B na mesma máquina (mediana ±2%, 3×10 s,
  8 threads, cliente C keep-alive). No codespace 4 vCPUs/16 GB: +0,62%
  (44.820 → 45.098 rps). Os 59.682 rps da PR #13 são a medição física da
  máquina de referência dele, não um número que outra máquina tenha de
  reproduzir.

## A ordem dos dois arrays casados

`TABELAS[]` e `TAM_TABELA[]` em `jinga_vm.c` são casados **por índice**. A
posição de `METODOS_QRBUILD`/`METODOS_QRIMAGE` (24 e 25) tem de ser a mesma
nos dois. A ordem errada fazia o índice 24 ler além do fim e dava segfault no
`--metadata`.

## Como conferir

```sh
sh scripts/verifica_extracao.sh            # gate completo (inclui ASan)
sh scripts/verifica_extracao.sh --rapido   # sem ASan, para iterar
```

Falhou um item, a fase é revertida inteira (regra 2 do plano) — não se
"conserta" o gate dentro do PR de extração.

## A ordem das opções na linha de comando (`--bytecode` e companhia)

Depois do nome do programa, tudo é `sys.argv` dele: `jinga tipos.pr --bytecode`
entrega `--bytecode` **ao programa**, não ao `jinga`. É o contrato do teste
diferencial contra o Python (`teste/ClangFILES/casos_python.c`, casos
`#218`/`#223`: `jinga filho.pr --check 日本` tem de ver `--check` em
`sys.argv`). Por isso as opções de leitura (`--tokens`, `--ast`,
`--contexto`, `--check`, `--bytecode`) vêm **antes** do arquivo:

```sh
jinga --bytecode tipos.pr     # desmonta o bytecode
jinga tipos.pr --bytecode     # roda tipos.pr com "--bytecode" em sys.argv
```

O `--help` diz isso desde o commit da Fase 3a.
