#!/bin/bash
# Bateria de equivalencia: cada .pr de teste/arm/ roda no `pool` (x86-64:
# interpretador + JIT x64) e no alvo de referencia; a saida tem que ser
# identica, byte a byte, e o codigo de saida tambem.
#
# Hoje o alvo de referencia e o INTERPRETADOR puro (JINGA_JIT=0). E o que o
# gerador ARM64 tera que reproduzir; quando ele entrar, o mesmo script o
# compara trocando so o comando:
#
#     ALVO="qemu-aarch64 ./pool" ./teste/arm/bateria.sh
#
# Os casos exercitam o que o gerador ARM cobre e o que ele NAO cobre (tem que
# sair pro interpretador): aritmetica tipada, recursao, colecao, objeto,
# excecao, gerador, closure, string, dict, match.
set -u
cd "$(dirname "$0")/../.." || exit 1
ALVO=${ALVO:-}
falhas=0
casos=0
for f in teste/arm/*.pr; do
    casos=$((casos + 1))
    ./pool "$f" > /tmp/arm_ref.txt 2>&1; rr=$?
    if [ -n "$ALVO" ]; then
        $ALVO "$f" > /tmp/arm_out.txt 2>&1; ro=$?
    else
        JINGA_JIT=0 ./pool "$f" > /tmp/arm_out.txt 2>&1; ro=$?
    fi
    if [ "$rr" != "$ro" ] || ! diff -q /tmp/arm_ref.txt /tmp/arm_out.txt >/dev/null; then
        falhas=$((falhas + 1))
        echo "DIFERENTE: $f (rc $rr/$ro)"
        diff /tmp/arm_ref.txt /tmp/arm_out.txt | head -20
    fi
done
echo "$casos casos, $falhas falhas"
[ "$falhas" = 0 ]
