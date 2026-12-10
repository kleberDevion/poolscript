#!/usr/bin/env bash
# Gate padrão do plano de modularização da VM (poolscript-arquitetura,
# PLANO-VM-MODULAR.md, "GATE PADRÃO"). Roda os itens e imprime PASS/FAIL por
# item, sempre — ninguém roda portão de mão.
#
#   scripts/verifica_extracao.sh            # gate completo
#   scripts/verifica_extracao.sh --rapido   # sem ASan (iteração local)
#
# Cada item é independente: o script NÃO para no primeiro vermelho, porque
# saber quantos e quais caíram é o que decide se a fase reverte.
#
# O `testar` roda duas vezes (JIT=1 e JIT=0) e compara o MESMO número de casos
# nos dois: divergência de contagem é falha de ambiente, não de código.
set -u
cd "$(dirname "$0")/.." || exit 1

RAPIDO=0
[ "${1:-}" = "--rapido" ] && RAPIDO=1

falhas=0
resultados=()

ok()   { resultados+=("PASS  $1"); }
bad()  { resultados+=("FAIL  $1"); falhas=$((falhas + 1)); }

# ── 1) compila ──────────────────────────────────────────────────────────────
if make pool >/tmp/gate_build.log 2>&1; then ok "make pool"
else bad "make pool (veja /tmp/gate_build.log)"; fi

# ── 2) suite: JIT=1 e JIT=0, mesmos números ─────────────────────────────────
conta() {   # conta() -> "N casos: X passaram, Y falharam"
  tail -1 "$1" 2>/dev/null
}
timeout 900 bin/testar >/tmp/gate_jit1.log 2>&1
n1=$(conta /tmp/gate_jit1.log)
if echo "$n1" | grep -q ", 0 falharam"; then ok "suite JIT=1 ($n1)"
else bad "suite JIT=1 ($n1)"; fi

JINGA_JIT=0 nice -n 19 timeout 900 bin/testar >/tmp/gate_jit0.log 2>&1
n0=$(conta /tmp/gate_jit0.log)
if echo "$n0" | grep -q ", 0 falharam"; then ok "suite JIT=0 ($n0)"
else bad "suite JIT=0 ($n0)"; fi

# a contagem tem que ser a MESMA nos dois modos (é o que o plano exige)
c1=$(echo "$n1" | grep -o '^[0-9]* casos')
c0=$(echo "$n0" | grep -o '^[0-9]* casos')
if [ -n "$c1" ] && [ "$c1" = "$c0" ]; then ok "mesma contagem nos dois modos ($c1)"
else bad "contagem diverge: JIT=1 '$c1' x JIT=0 '$c0'"; fi

# ── 3) ASan/UBSan/LSan ──────────────────────────────────────────────────────
if [ "$RAPIDO" = 0 ]; then
  if make check-asan >/tmp/gate_asan.log 2>&1; then ok "check-asan"
  else bad "check-asan (veja /tmp/gate_asan.log)"; fi
else
  resultados+=("SKIP  check-asan (--rapido)")
fi

# ── relatório ───────────────────────────────────────────────────────────────
printf '%s\n' "${resultados[@]}"
if [ "$falhas" -eq 0 ]; then
  echo "GATE PASS"
  exit 0
fi
echo "GATE FAIL ($falhas)"
exit 1
