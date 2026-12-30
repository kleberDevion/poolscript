# poolscript / Jinga — regras para agentes

Leia este arquivo antes de trabalhar no repo. A fonte do plano da modularização
é `kleberDevion/poolscript-arquitetura` (`PLANO-VM-MODULAR.md`,
`REGISTRO-DECISOES.md`); o detalhe por fase fica em `notas/MODULARIZACAO-VM.md`.
O estado corrente do repo é `git log --oneline -5` — não confie em suposição.

## A máquina é do usuário

- **O usuário manda na máquina dele.** Faça o que ele mandou, no lugar que
  ele mandou, sem contestar, sem trocar o destino por conta própria e sem
  oferecer workaround no lugar. Se ele pediu instalação em `/usr`/
  `/usr/local`, instale lá; não redirecione para `~/.local` nem fique
  repetindo a alternativa que ele recusou.
- Use a senha de `sudo` que ele fornecer quando o pedido exigir privilégio;
  não evite o pedido por causa dela.
- Não mexa em arquivos, projetos ou diretórios dele fora do pedido. Anote o
  que aprendeu na doc certa, não no meio dos arquivos dele.
- **Não dê por resolvido o que não rodou, e não diga "zero pendências"** —
  ele odeia. Mostre a saída do que rodou e o que ficou faltando.
- **Erro de escrita hardcoded, de conferência, de gestão de memória ou de
  limite de array com quantidade em bytes é bobagem imperdoável ("coisa de
  mangolóide").** Ele releva erro sério; não releva os bobões. Conferir o
  valor/convenção antes de escrever (ex.: 1 KB = 1024 bytes, IO_BUF = 1<<16),
  não repetir literal mágico já definido no repo, não copiar/presum pra
  caminho que não existe. Antes de entregar, releia o próprio diff.

## Versionamento e bump (obrigatório)
- **Todo update tem bump de versão.** Commit que toca `vm/`, `libs/` ou
  `editor/vscode/` sobe `vm/ps_versao.h` com `scripts/bump.pr` (o mesmo
  commit ou um commit de bump logo depois; um bump pode cobrir um lote de
  commits, mas não pode faltar num em que o motor mudou). Nunca editar
  `PS_VERSAO` à mão: `bump.pr` atualiza `md/jinga.md`, `docs/Jinga.md` e o
  `md/JINGA-TUDO.md` marcado junto. Depois do bump, `make pool` pra o
  binário responder a versão nova.
- O portão `scripts/confere_bump.pr` (no `make check`) reprova commit novo
  que mexe no motor sem subir `vm/ps_versao.h`.
- A versão da linguagem é base 100: `20.1.1` -> `30.3.10` é um salto
  deliberado (não semver), não se “corrige” de volta.
## Regras da modularização da VM (`vm/jinga_vm.c`)

- **Movimento, não reescrita (D2).** Cada fase move um bloco para um TU novo
  (`vm/drv_*.c`) e troca `static` por declaração em `vm/jinga_vm_interno.h`.
  Zero mudança de lógica. Código que atravessa a fronteira ganha o nome
  `ps_vm_*`; as tabelas (`METODOS_*`, `MOD_*`) levam o tamanho no declarador
  do `extern` (`[N]`) e a entrada correspondente fica em `TABELAS[]`/
  `TAM_TABELA[]`/`GC_INFO[]`/`MODULOS[]` no núcleo — os dois arrays são
  casados **por índice**; mudar a posição de um sem o outro faz segfault no
  `--metadata`.
- **Um TU novo por fase (D5), uma sub-fase por commit.** Falhou o gate, a
  fase é revertida inteira — não se conserta lógica dentro do commit de
  movimento (D2).
- **Gate de toda fase:** `make pool` sem warning, `scripts/verifica_extracao.sh`
  completo (suíte 10.435/10.435 em `JINGA_JIT=1` e `JINGA_JIT=0`, contagens
  iguais, `make check-asan` limpo, depurador) = `GATE PASS`.
- Ordem (D3): 3e http → 4 jinker → 5 exceções → 6 async → 7 JIT-bridge →
  8 núcleo final.

## Doc e contrato motor × doc (o erro que já custou caro)

- **A doc descreve o MOTOR, não o contrário.** O parâmetro no título da
  página e no bloco ```assinatura tem que ser o **nome exato** que o motor
declara (a string `params`da tabela`METODOS*\*`/`MembroMod`no`drv*_.c`,
que é o que `./bin/pool --metadata`expõe). Exemplo real:`METODOS_MONGOCOL`declara`update(filtro,atualizacao)`, `remove(filtro)`, `count(filtro=Null)`;
as páginas `docs/psodbc/MongoCollection/{update,remove,count}/_.md`, o
índice `MongoCollection.md`e`docs/psodbc.md`diziam`query`/`novo`— e o
portão`scripts/audita_doc.pr` reprovava. O certo é alinhar a doc ao motor
  (ou mudar a tabela do driver de propósito, no commit próprio, e a doc junto).
- **Confira os três lugares:** a página do método (título + ```assinatura +
tabela de parâmetros), o índice do tipo (`docs/psodbc/<Tipo>/<Tipo>.md`) e
a página do módulo (`docs/psodbc.md`). Um nome velho num deles passa por
  grep e falha no portão.
- **Antes de declarar `make check` verde**, rodar os portões de doc:
  `./bin/pool scripts/audita_doc.pr`, `./bin/pool teste/jingaFILES/confere_cobertura_doc.pr`,
  `./bin/pool scripts/conserta_barra_doc.pr --portao`. `audita_doc` sai != 0
  se QUALQUER página diverge do motor (título, parâmetros, tipo de retorno)
  e é pré-condição do `make check`.
- **Divergência crônica doc × motor é falha de gestão, não dívida aceita.**
  Mudança de sintaxe/tipo no parser (`vm/ps_parser.c`, `vm/ps_tipos.def`,
  `vm/ps_simbolos.def`) tem que atualizar `docs/linguagem/gramatica.md` e o
  reconhecedor/gerador no mesmo commit, com o P4 (`confere_gramatica.pr`)
  verde. Não se normaliza deixar esse portão vermelho.
- A catraca `teste/portoes_conhecidas.txt` foi esvaziada no commit `1d5213b`;
  não a recrie para "calar" falha nova — corrija a doc.
- No Jinga atual a sintaxe é `{ }`, não `:` (ex.: `try { ... } catch (E e) { }`);
  `type(e)` devolve string, não objeto com `__name__`. `catch` pega o erro
  com `post(e)`. Não use isso em exemplo de doc — os blocos ```ps rodam.

## Ambiente e verificações

- **Sempre compile os bins depois de mexer no motor**: `make pool` (e
  `make testar`/`make jinga` quando o que já está no executável importa).
  Não use um binário velho do PATH (`/usr/bin/jinga` e `/usr/local/bin/jinga`,
  quando existe, podem ser antigos) para rodar scripts — rode com `./bin/pool`
  do repo, recompilado.
- **Todos os bins, não só o `pool`**: após qualquer mudança no motor/libs
  recompile `make pool testar unidade pool-asan pool-debug pool-fuzz pool-oom`
  (os quatro últimos passam de 120 s — rode destacado com `setsid`). Um
  binário velho em `bin/` mascara defeito novo nas checagens que o usam.
- `make pool` gera `bin/pool` (compila pra `bin/.pool.tmp` e move — não
  escreva direto em `bin/pool`). Em máquina com mongoc 2.x:
  `MONGO2_INC="$(pkg-config --cflags-only-I mongoc2 2>/dev/null)" make pool`
  (o `scripts/verifica_extracao.sh` já faz isso).
- `make check` e o gate passam de 120 s: **rode destacado** com `setsid sh -c
'... > log 2>&1; echo done > flag'` e depois espere o arquivo de flag;
  o comando do terminal tem teto de 120 s e mata o processo.
- `make install PREFIXO=/tmp/pfx DADOS=/tmp/pfx/share` é um teste rápido e
  seguro do alvo de instalação (não mexe em `/usr`).
- **`make install` instala em `/usr` (`PREFIXO ?= /usr`), não em `/usr/local`.**
  A máquina tem programas que abrem terminal com PATH enxuto
  (`/usr/sbin:/usr/bin:/sbin:/bin`) — o RustDesk é um: o processo dele em
  `/proc/<pid>/environ` mostra isso, e `/usr/local/bin` fica de fora. Por
  isso `jinga`/`jpkg`/`pool`/`psl`/`jinga-lsp` moram em `/usr/bin` e a doc, o
  LSP e os scripts em `/usr/share/jinga`. Não instale em `/usr/local` nem
  duplique nas duas árvores: duas cópias com versões diferentes mantêm um
  binário velho no PATH.
- O `/usr/local/bin` era do `PREFIXO ?= /usr/local` de antes; se achar copias
  antigas lá, remova antes de reinstalar em `/usr` (`rm -f` dos nomes e
  `rm -rf /usr/local/share/jinga`).
- `--check` recebe um arquivo `.pr`, não markdown.
- Não rode `git stash` no meio de um build/verificação em background: o
  stash some com o working tree enquanto o processo lê o `bin/pool`.
- Commit no padrão das fases: `vm modular FASE 3d: vm/drv_db.c (...)`.
  Registre a fase em `notas/MODULARIZACAO-VM.md` (tabela + o que leva/deixa +
  portão) e, no repo `poolscript-arquitetura`, em `EXECUCAO.md`.

## Clareza sobre erros e sobre o que foi dito
(regras do CLAUDE.md do projeto que valem para o agente — leia `CLAUDE.md`
também: ele guarda a ordem de trabalho, o critério doc × motor, o binário do
PATH e o uso do codespace.)
- **Diga exatamente onde está o erro, e de que lado.** Antes de propor
  conserto ou de chamar algo de defeito, identifique qual peça diverge:
  o motor, o driver (`vm/drv_*.c`), a doc (`docs/...`) ou o programa `.pr`.
  Se não tiver certeza, diga que não verificou e como verificar — não
  chute nem descreva o erro em termos vagos como "deu erro no mongo".
- **Não declare pronto o que não rodou.** Mostre a saída do que rodou; diga
  o que rodou e o que não rodou (ex.: `make check-asan` que não terminou).
  Um portão que não passou é falha, mesmo que "já fosse assim antes".
- **Não confunda movimento/extração com correção.** Se um portão falha por
  um defeito pré-existente, diga isso com o commit/evidência (ex.: "também
  falha no `d1febbb`"), e não conserte dentro do commit de movimento (D2).
- **Não invente nomes, caminhos ou sintaxe.** Consulte o próprio motor
  (`./bin/pool --metadata`, o arquivo) e a doc atual antes de afirmar algo.
  Se um arquivo/registro não existir, diga; não suponha.
- **Registre o que foi aprendido na doc certa** (`AGENTS.md` para regras
  para agentes; `notas/` para o detalhe técnico; `poolscript-arquitetura`
  para o plano) em vez de deixar só na conversa.
