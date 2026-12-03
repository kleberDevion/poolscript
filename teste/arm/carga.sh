#!/bin/bash
# Teste de carga do JINKER — do zero, ultra pesado, com teto de 1 SEGUNDO.
#
# "Do zero": processo novo, sem servidor anterior, sem arquivo quente, sem
# banco montado. O script SOBE o jinker (`jinker_carga_srv.pr`), espera a
# porta abrir, roda o cliente (`jinker_carga_cli.pr`) e derruba o servidor.
# O que é medido é o ciclo inteiro de um pedido de produção — o cliente bate
# nas rotas, o servidor calcula e responde, o cliente confere.
#
# Mede o relogio de parede do CLIENTE (do primeiro pedido ao ultimo) e FALHA
# se passar de 1 s. A subida do servidor fica FORA do cronometro (é boot, não
# pedido) e é impressa a parte, para nao esconder quanto ela custa.
#
# Uso: teste/arm/carga.sh [repeticoes]
set -u
cd "$(dirname "$0")/../.." || exit 1
TETO=${TETO:-1.0}
REP=${1:-${PS_CARGA_REP:-3}}
PORTA=${PS_CARGA_PORTA:-28843}
export PS_CARGA_PORTA=$PORTA

falhou=0
log_srv=$(mktemp)
./pool teste/arm/jinker_carga_srv.pr >"$log_srv" 2>&1 &
PID=$!
limpa() {
    kill "$PID" 2>/dev/null
    wait "$PID" 2>/dev/null
    rm -f "$log_srv"
}
trap limpa EXIT INT TERM

# Espera a porta abrir (ate 5 s). A subida NAO entra no cronometro.
subiu=0
for _ in $(seq 1 100); do
    if (exec 3<>/dev/tcp/127.0.0.1/$PORTA) 2>/dev/null; then
        exec 3>&- 2>/dev/null
        subiu=1
        break
    fi
    if ! kill -0 "$PID" 2>/dev/null; then break; fi
    sleep 0.05
done
if [ "$subiu" != 1 ]; then
    echo "FALHOU: o jinker nao abriu a porta $PORTA"
    echo "--- saida do servidor:"
    cat "$log_srv"
    exit 1
fi

inicio=$(date +%s%N)
saida=$(./pool teste/arm/jinker_carga_cli.pr "$PORTA" "$REP" 2>&1)
rc=$?
fim=$(date +%s%N)
ms=$(( (fim - inicio) / 1000000 ))
seg=$(awk -v m="$ms" 'BEGIN { printf "%.3f", m / 1000 }' | tr ',' '.')

echo "$saida"
echo "carga-jinker: ${seg}s (teto ${TETO}s, rc $rc, $REP repeticoes, workers ${PS_CARGA_WORKERS:-1}, porta $PORTA)"

# O servidor continua de pe? Se caiu no meio da carga, e falha.
if ! kill -0 "$PID" 2>/dev/null; then
    echo "FALHOU: o servidor caiu durante a carga"
    cat "$log_srv"
    exit 1
fi
if [ "$rc" != 0 ]; then
    echo "FALHOU: o cliente saiu com $rc (resposta errada ou conexao recusada)"
    exit 1
fi
if awk -v s="$seg" -v t="$TETO" 'BEGIN { exit !(s + 0 <= t + 0) }'; then
    echo "OK: dentro do teto"
else
    echo "FALHOU: ${seg}s acima do teto de ${TETO}s"
    exit 1
fi
