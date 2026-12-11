#!/bin/sh
# scripts/verifica_extracao.sh — o portão padrão do PLANO-VM-MODULAR.md.
#
# A regra 1 do plano é "movimento, não reescrita". Um portão que só olha
# "compila?" não percebe que o movimento mudou comportamento; e o de antes
# (rodar cada item na mão) dependia de alguém lembrar da ordem. Este script é
# a ordem, escrita uma vez: cada item imprime PASS/FAIL e o todo só sai 0 com
# todos verdes.
#
# Uso:
#   scripts/verifica_extracao.sh            # gate completo (inclui ASan)
#   scripts/verifica_extracao.sh --rapido   # sem ASan (iteração)
#   scripts/verifica_extracao.sh --sem-build  # confia no bin/pool atual
#
# Nada aqui "conserta" nada: falhou, o PR da fase é revertido (regra 2).
# As flags do mongoc vêm do pkg-config porque esta máquina tem 2.5.8 e o
# Makefile aponta para 1.0 — o problema é do ambiente, não do portão.

set -u
cd "$(dirname "$0")/.." || exit 2

RAPIDO=0
SEM_BUILD=0
for a in "$@"; do
    case "$a" in
        --rapido)    RAPIDO=1 ;;
        --sem-build) SEM_BUILD=1; RAPIDO=1 ;;
        *) echo "opção desconhecida: $a" >&2; exit 2 ;;
    esac
done

# o nome do arquivo temporário é fixo por processo: rodar duas cópias do
# script (o que a gente faz ao depurar o portão) não pode fazer uma apagar a
# saída da outra no meio.
TMPD=$(mktemp -d "${TMPDIR:-/tmp}/gate.XXXXXX") || exit 2
trap 'rm -rf "$TMPD"' EXIT INT TERM

FALHAS=0
passa() { printf 'PASS  %s\n' "$1"; }
falha() { printf 'FAIL  %s\n' "$1"; FALHAS=$((FALHAS + 1)); }
# roda em silêncio, guarda a saída, decide pelo código de saída
roda() {   # roda <rotulo> <comando...>
    rotulo=$1; shift
    if "$@" > "$TMPD/out" 2>&1; then passa "$rotulo"
    else falha "$rotulo"; sed 's/^/      | /' "$TMPD/out" | tail -15; fi
}

MONGO2="$(pkg-config --cflags-only-I mongoc2 2>/dev/null || true)"

# 1. compila (o próprio `make`, sem contorno)
if [ "$SEM_BUILD" -eq 0 ]; then
    roda "make pool" make -B bin/pool MONGO2_INC="$MONGO2"
fi
[ -x bin/pool ] || { falha "bin/pool existe"; echo; echo "GATE FAIL ($FALHAS)"; exit 1; }

# 2. suíte nos DOIS modos — e as contagens têm de bater entre si (regra 3)
JINGA_JIT=1 bin/testar > "$TMPD/jit1" 2>&1
R1=$?; C1=$(grep -oE '[0-9]+ casos' "$TMPD/jit1" | head -1 | cut -d' ' -f1)
JINGA_JIT=0 bin/testar > "$TMPD/jit0" 2>&1
R0=$?; C0=$(grep -oE '[0-9]+ casos' "$TMPD/jit0" | head -1 | cut -d' ' -f1)

if [ "$R1" -eq 0 ] && [ "$R0" -eq 0 ]; then
    passa "suíte JIT=1 e JIT=0 (${C1:-?} / ${C0:-?})"
else
    falha "suíte JIT=1 e JIT=0"
    tail -5 "$TMPD/jit1" | sed 's/^/      | /'
    tail -5 "$TMPD/jit0" | sed 's/^/      | /'
fi
if [ -n "${C1:-}" ] && [ "$C1" = "${C0:-}" ]; then
    passa "contagem igual nos dois modos ($C1)"
else
    falha "contagem difere entre JIT=1 ($C1) e JIT=0 ($C0)"
fi

# 3. ASan/UBSan/LSan (regra 4) — fica de fora só no --rapido
if [ "$RAPIDO" -eq 0 ]; then
    roda "make check-asan" env MONGO2_INC="$MONGO2" make check-asan
else
    printf 'SKIP  make check-asan (--rapido)\n'
fi

# 4. portões específicos de fase, quando existirem
if [ -f teste/jingaFILES/depurador.pr ]; then
    roda "depurador (pool --debug)" bin/pool teste/jingaFILES/depurador.pr
fi

echo
if [ "$FALHAS" -eq 0 ]; then echo "GATE PASS"; exit 0; fi
echo "GATE FAIL ($FALHAS)"; exit 1
