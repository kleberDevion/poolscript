#!/bin/bash
# Mede a carga variando a rajada (REP de pedidos grandes). Uso:
#   teste/arm/mede.sh 3 5 7
set -u
cd "$(dirname "$0")/../.." || exit 1
PORTA=28839
export PS_CARGA_PORTA=$PORTA
for REP in "$@"; do
    sed "s/^REP = .*/REP = $REP/" teste/arm/jinker_carga_cli.pr > /tmp/cli_carga.pr
    ./pool teste/arm/jinker_carga_srv.pr >/tmp/srv_carga.log 2>&1 &
    PID=$!
    for _ in $(seq 1 100); do
        (exec 3<>/dev/tcp/127.0.0.1/$PORTA) 2>/dev/null && { exec 3>&-; break; }
        sleep 0.05
    done
    s=$(date +%s%N)
    out=$(./pool /tmp/cli_carga.pr "$PORTA" 2>&1)
    e=$(date +%s%N)
    echo "REP=$REP: $(( (e - s) / 1000000 )) ms | $(echo "$out" | tail -1)"
    kill "$PID" 2>/dev/null
    wait "$PID" 2>/dev/null
done
