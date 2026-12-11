# Modularização da VM: o que já saiu de `jinga_vm.c`

O plano **não mora aqui**: ele mora no repositório
[`kleberDevion/poolscript-arquitetura`](https://github.com/kleberDevion/poolscript-arquitetura)
(repositório privado). Lá estão os três documentos que este repositório cita:

| Documento | O que é |
|---|---|
| `MAPA-PROJETO.md` | AST/mapa do projeto: pipeline, módulos, mapa de calor de `jinga_vm.c` |
| `PLANO-VM-MODULAR.md` | o plano rígido em 9 fases: entrada/saída, gates, ordem de corte, rollback |
| `REGISTRO-DECISOES.md` | D1..D5: por que o dispatch não se separa, por que os drivers saem primeiro, etc. |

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
| 3a | O driver do módulo `qrcode` (QRFile, QRImage, o builder QRCode, `MOD_QRCODE`) | `vm/drv_qr.c` | (este commit) |

Próximas, na ordem do plano (D3): 3b mail, 3c mongo, 3d db, 3e http, 4
jinker, 5 exceções, 6 async, 7 JIT-bridge, 8 núcleo final.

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
