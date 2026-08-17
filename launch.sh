#!/bin/sh
# launch.sh K N MOD NWORKERS OUTDIR
#
# Detaches NWORKERS runner.sh processes and exits.  Refuses to start if logs for
# this (k,n) already exist, because harvest.sh sums every RESULT line it finds
# and a second run appending to the same logs would double-count shards.

K=$1; N=$2; MOD=$3; NW=$4; OUT=$5
cd "$(dirname "$0")" || exit 1
mkdir -p "$OUT"

if ls "$OUT"/k${K}-n${N}-w*.log >/dev/null 2>&1; then
  echo "REFUSING: logs for k=$K n=$N already exist in $OUT; move them aside first"
  exit 1
fi

w=0
while [ "$w" -lt "$NW" ]; do
  nohup ./runner.sh "$K" "$N" "$MOD" "$w" "$NW" "$OUT" >/dev/null 2>&1 </dev/null &
  w=$((w + 1))
done

sleep 2
echo "launched $NW workers for k=$K n=$N mod=$MOD at $(date -u +%FT%TZ)"
pgrep -fl "runner.sh $K $N $MOD" | head -40
