#!/bin/sh
# harvest.sh OUTDIR K N MOD
#
# Sums the per-shard RESULT lines of a sharded census and refuses to report a
# total unless every shard 0..MOD-1 is present exactly once.  Also greps for
# survivors and aborts.

OUT=$1; K=$2; N=$3; MOD=$4
PAT="k${K}n${N}r"

echo "=== harvest k=$K n=$N mod=$MOD from $OUT ==="

grep -h "^RESULT .*tag=${PAT}" "$OUT"/k${K}-n${N}-w*.log 2>/dev/null > /tmp/h.$$

shards=$(sed -n "s/.*tag=${PAT}\([0-9]*\)m${MOD} .*/\1/p" /tmp/h.$$ | sort -n)
nshards=$(echo "$shards" | grep -c .)
nuniq=$(echo "$shards" | sort -nu | grep -c .)

echo "shards with a RESULT line: $nshards (distinct $nuniq) of $MOD"

if [ "$nshards" -ne "$nuniq" ]; then
  echo "STATUS: BROKEN — duplicate shard results (a worker was started twice?)"
elif [ "$nshards" -ne "$MOD" ]; then
  echo "STATUS: PARTIAL — $((MOD - nshards)) shards still missing; totals below are a lower bound"
else
  echo "STATUS: COMPLETE — every shard accounted for exactly once"
fi

awk '{
  for (i = 1; i <= NF; i++) {
    split($i, a, "=");
    if (a[1] == "generated") g += a[2];
    else if (a[1] == "kfree")     f += a[2];
    else if (a[1] == "chi_eq_k")  c += a[2];
    else if (a[1] == "split")     s += a[2];
    else if (a[1] == "survivors") v += a[2];
  }
} END {
  printf "generated=%d kfree=%d chi_eq_k=%d split=%d survivors=%d\n", g, f, c, s, v;
  if (c != s + v) printf "INCONSISTENT: chi_eq_k != split + survivors\n";
}' /tmp/h.$$

echo "--- survivor lines (expect none) ---"
grep -h "^SURVIVOR" "$OUT"/k${K}-n${N}-w*.log 2>/dev/null || echo "(none)"
echo "--- abort lines (expect none) ---"
grep -h "^ABORT\|^FATAL" "$OUT"/k${K}-n${N}-w*.log 2>/dev/null || echo "(none)"
echo "--- worker completion ---"
grep -h "^DONE" "$OUT"/k${K}-n${N}-w*.log 2>/dev/null | sort || echo "(no worker finished yet)"

rm -f /tmp/h.$$
