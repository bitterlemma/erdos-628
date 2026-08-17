#!/bin/sh
# runner.sh K N MOD WORKER NWORKERS OUTDIR
#
# One worker of a sharded (k,n) census.  Worker w takes geng shards
# w, w+NW, w+2NW, ... of MOD and appends one RESULT line per shard to its own
# log, so a partially finished run is still exactly harvestable.
#
# dcscan exits nonzero if its two independent algorithms ever disagree; that is
# the pipeline's last stage, so a disagreement aborts this worker loudly rather
# than being averaged into a total.

K=$1; N=$2; MOD=$3; W=$4; NW=$5; OUT=$6
LOG="$OUT/k${K}-n${N}-w${W}.log"

echo "START worker=$W k=$K n=$N mod=$MOD nworkers=$NW pid=$$ host=$(hostname) date=$(date -u +%FT%TZ)" >> "$LOG"

r=$W
while [ "$r" -lt "$MOD" ]; do
  ./geng -q -c -d$((K+1)) "$N" "$r/$MOD" 2>/dev/null | ./dcscan -k "$K" -n "$N" --tag "k${K}n${N}r${r}m${MOD}" >> "$LOG" 2>&1
  rc=$?
  if [ "$rc" -ne 0 ]; then
    echo "ABORT shard=$r rc=$rc date=$(date -u +%FT%TZ)" >> "$LOG"
    exit 1
  fi
  r=$((r + NW))
done

echo "DONE worker=$W date=$(date -u +%FT%TZ)" >> "$LOG"
