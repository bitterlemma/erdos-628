# erdos-628 — the order-13 double-critical census, completed at `k = 6` and `k = 7`

Artifacts for a computational contribution to
[Erdős problem #628](https://www.erdosproblems.com/628) and its
[forum thread](https://www.erdosproblems.com/forum/thread/628), by the
Bitter Lemma project (`bitterlemma@gmail.com` — monitored; questions and
requests answered).

## The claim

The `a = 2` case of Erdős–Lovász Tihany (`b = k−1`) reduces to the
**Double-Critical Graph Conjecture**: every double-critical `k`-chromatic graph
is `K_k`, where double-critical means `χ(G − {x,y}) = k − 2` for every edge `xy`.
**None of that reduction is ours**, and neither is the candidate space, the
generation command or the filter order — see "Prior work" below.

What is claimed here is one finite statement:

> There is no noncomplete connected double-critical `k`-chromatic graph on 13
> vertices, for `k = 6` and for `k = 7`.

Those were the two open cells at order 13. Five counts per cell, each computed
twice on different hardware with a different shard decomposition:

| `(k,n)` | generated | `K_k`-free | `χ = k` | `(2,k−1)`-splittable | survivors |
|---|---|---|---|---|---|
| `(7,13)` | 77,423,446 | 68,389,280 | 5,332,525 | 5,332,525 | **0** |
| `(6,13)` | 12,371,706,156 | 8,036,464,642 | 2,468,617,015 | 2,468,617,015 | **0** |

"Generated" is the connected graphs on 13 vertices with `δ ≥ k+1`; a survivor
would be a counterexample candidate. Every one of the 2,468,617,015 graphs with
`χ = 6` had an edge `xy` with `χ(G − {x,y}) ≥ 5`, and the split witness was
verified on each. `RUNS.md` fixes all of these definitions precisely.

**Order 13 therefore closes, from four sources, one of them ours.** `k ≤ 5` is
known for all orders and is not ours. `k = 6, 7` is the work here. `k = 8..11` is
the source report's, reproduced here as a control before any new cell was run.
`k ≥ 12` is vacuous at `n = 13`, since `n ≥ k+2`. Within our own increment,
`(7,13)` was nearly within the report's reach — 77 million graphs, 291
core-seconds. The substantial new computation is `(6,13)`, 12.4 billion graphs.

### Prior work

Kriesell and Pedersen (*Discrete Math. Theor. Comput. Sci.*, 2015) verified the
conjecture for all graphs on at most 12 vertices, with Sage and nauty `geng`.
Our reproduction of that census is labelled a control throughout and is never a
result.

A working report at [`erdosproblemaday.com/report/628`](https://erdosproblemaday.com/report/628)
(AI-disclosed, marked PARTIAL, 27 July 2026) carried order 13 to
`k = 8, 9, 10, 11`, stopped there, and left `(6,13)` and `(7,13)` open with an
estimate of about `1.06 × 10¹⁰` candidates for the former. Everything here is
that report's framing, unchanged, run to the end: its Lemma 2 and its Corollary
4 (which is Proposition 9 of Kawarabayashi, Pedersen and Toft,
[arXiv:0810.3133](https://arxiv.org/abs/0810.3133)) are what cut the search space
down, and they are cited, not reproved.

The measured `(6,13)` candidate count is 17% above that report's single-shard
extrapolation, which had warned in its own words that "shard balance is not
guaranteed". It was right to: `geng`'s shards are extremely uneven, and §5 of
`RUNS.md` measures how uneven.

## Not claimed

* **No progress on the conjecture itself.** This is finite evidence about graphs
  on 13 vertices and nothing more. The missing lemma — no noncomplete
  double-critical `k`-chromatic graph for `k ≥ 6`, at *any* order — is exactly
  where it was, and a census cannot supply it.
* **Nothing about Erdős–Lovász Tihany beyond that finite statement**: not about
  the other unsettled `(a,b)` pairs, and not about the `a = 2` branch in general.
* **No asymptotic content and no growth claim** from the table. The counts are
  what they are at `n = 13`. Order 14 was not attempted; `(6,14)` scales by
  roughly the factor `12 → 13` did, which is on the order of `10⁴` core-hours.
* **Nothing formally verified.** None of this is machine-checked in a proof
  assistant. The problem page's linked formal statement
  (`google-deepmind/formal-conjectures`) is statement-only with every proof
  `sorry`, and nothing here changes that.
* **`k ≤ 5` is not ours** and is not reproved here; it is known for all orders.
* **`k = 8..11` at order 13 is not ours.** It is the source report's, and our
  run of it is control C2.

## What is in the repository

```
README.md
RUNS.md                  definitions, the exact commands, the shard scheme, the four
                         passes, the controls, nauty provenance, and two limitations
                         of the harness
LICENSE                  MIT
.gitignore

dcscan.c                 the scanner (C11, no dependencies).  Reads graph6, applies the
                         filter chain, decides every clique and colouring predicate twice
                         by algorithms sharing no code path, and aborts on disagreement.
                         Also --probe mode, which bypasses the universe filter so the
                         planted controls can be tested
refcheck.py              the third implementation, written against the source report's
                         prose rather than against dcscan.c: chromatic number by
                         exhaustive set-partition search, cliques by itertools.  Slow;
                         reaches the control classes only
planted.py               emits the ten C3 control graphs, with --list giving the answer
                         expected for each and why

runner.sh                one sharded worker; one RESULT line per geng shard
launch.sh                detaches N workers; refuses to append to existing logs
harvest.sh               sums the shards; refuses a total unless every shard is present
                         exactly once, and cross-checks chi_eq_k == split + survivors

controls/
  c1_le12_x86_64_nauty288.out    C1, the census through 12 vertices, both passes
  c1_le12_arm64_nauty293.out
  c2_n13_x86_64_nauty288.out     C2, the report's four closed order-13 cells, both passes
  c2_n13_arm64_nauty293.out
  c1_python_refcheck.out         refcheck.py on six control classes
  refcheck_8_13.out              refcheck.py on the order-13 class (8,13)

runs/x86_64/             pass A: x86_64, nauty 2.8.8 built from source
  k6-n13-w{0..11}.log      (6,13) at mod 1000, 12 workers
  k7-n13-w{0..9}.log       (7,13) at mod 100, 10 workers
  launch-k6n13.log         the launcher's own record for the (6,13) run
runs/arm64/              pass B: arm64, nauty 2.8.8 built from source
  k6-n13-w{0..10}.log      (6,13) at mod 997, 11 workers
  k7-n13-w{0..9}.log       (7,13) at mod 97, 10 workers
  launch-k6n13.log
```

That is the whole repository. The per-shard logs are the primary evidence —
2,194 `RESULT` lines, about 460 KB — and **every total above re-derives from
them alone**, by the command below, without touching either machine.

Three things are deliberately absent. **No copy of nauty**: `geng` is upstream
software, and `RUNS.md` §8 gives the version, the download URL, its sha256 and
how the binaries were validated instead. **No compiled binaries**: `dcscan`
builds from `dcscan.c` in one command, below. **No copy of the source report's
own code or outputs**: all four of its published artifact URLs return HTTP 404,
so its three published SHA-256 values are uncheckable and everything here was
reimplemented from its prose.

An independent cross-audit of this work is in progress. Its appendix — covering
a symmetry-free chromatic-number oracle run on real candidates from both new
cells, and scans with the two filters of `RUNS.md` §2 removed — is **not** in
this repository yet, and nothing stated here depends on it.

## Checking it

A C compiler, Python 3, and nauty's `geng` on `$PATH` for anything that
regenerates graphs. Every command in this section was run inside *this*
repository, in this state, before it was deposited. Timings are wall-clock on one
arm64 laptop (nauty 2.9.3, Apple clang 17) that was doing other work at the time,
so read them as an order of magnitude. Note that this is a **different
architecture and a different nauty version** from the ones that produced the logs
in `runs/`, which is the point of several of the checks below.

### Build the scanner

```sh
cc -O2 -o dcscan dcscan.c
```

No warnings, no dependencies.

### The totals, re-derived from the shipped logs alone

This needs no compiler and no `geng` — it reads the logs and nothing else:

```sh
./harvest.sh runs/x86_64 6 13 1000
./harvest.sh runs/arm64  6 13 997
./harvest.sh runs/x86_64 7 13 100
./harvest.sh runs/arm64  7 13 97
```

giving, respectively,

```
shards with a RESULT line: 1000 (distinct 1000) of 1000
STATUS: COMPLETE — every shard accounted for exactly once
generated=12371706156 kfree=8036464642 chi_eq_k=2468617015 split=2468617015 survivors=0

shards with a RESULT line: 997 (distinct 997) of 997
STATUS: COMPLETE — every shard accounted for exactly once
generated=12371706156 kfree=8036464642 chi_eq_k=2468617015 split=2468617015 survivors=0

shards with a RESULT line: 100 (distinct 100) of 100
STATUS: COMPLETE — every shard accounted for exactly once
generated=77423446 kfree=68389280 chi_eq_k=5332525 split=5332525 survivors=0

shards with a RESULT line: 97 (distinct 97) of 97
STATUS: COMPLETE — every shard accounted for exactly once
generated=77423446 kfree=68389280 chi_eq_k=5332525 split=5332525 survivors=0
```

Each also prints the survivor, abort and worker-completion sections; all four
report no `SURVIVOR` line, no `ABORT` or `FATAL` line, and every worker `DONE`.
`harvest.sh` reports `STATUS: BROKEN` instead of a total if any shard appears
twice, and `PARTIAL` if any is missing.

Independently of `harvest.sh`, the same totals and the per-shard invariants:

```sh
cat runs/*/*.log | awk '/^RESULT/{for(i=1;i<=NF;i++){split($i,a,"=");v[a[1]]=a[2]} n++;
  if(v["read"]!=v["generated"])e1++; if(v["chi_eq_k"]!=v["split"]+v["survivors"])e2++;
  if(v["kfree"]>v["generated"])e3++; if(v["chi_eq_k"]>v["kfree"])e4++}
  END{printf "RESULT lines=%d  read!=generated:%d  chi!=split+surv:%d  kfree>gen:%d  chi>kfree:%d\n",n,e1,e2,e3,e4}'
```

```
RESULT lines=2194  read!=generated:0  chi!=split+surv:0  kfree>gen:0  chi>kfree:0
```

### Reproduce a shipped shard exactly

The strongest cheap check in this repository, because it reproduces the
enumeration rather than a total: the `fnv1a` field hashes the exact graph6 byte
stream `geng` fed to `dcscan`, in order, so matching it means the same graphs
arrived in the same sequence.

```sh
grep -h 'tag=k7n13r0m100 ' runs/x86_64/k7-n13-w0.log
geng -q -c -d8 13 0/100 | ./dcscan -k 7 -n 13 --tag k7n13r0m100      # 1.5 s
```

Both lines:

```
RESULT tag=k7n13r0m100 k=7 n=13 read=726469 generated=726469 kfree=641685 chi_eq_k=46145 split=46145 survivors=0 fnv1a=f5ca2ee896922808
```

and the same for a shard of the big cell, which is the one worth doing:

```sh
grep -h 'tag=k6n13r0m1000 ' runs/x86_64/k6-n13-w0.log
geng -q -c -d7 13 0/1000 | ./dcscan -k 6 -n 13 --tag k6n13r0m1000    # 44 s
```

```
RESULT tag=k6n13r0m1000 k=6 n=13 read=10607826 generated=10607826 kfree=7040329 chi_eq_k=1979533 split=1979533 survivors=0 fnv1a=3dda8932b4d30763
```

Both matched byte for byte, hash included, against logs written by a
source-built nauty 2.8.8 on x86_64.

### The planted controls

```sh
python3 planted.py | ./dcscan --probe      # instant
python3 planted.py --list
```

Ten graphs, ten agreements: `K_3 … K_7` accepted as double-critical, and `C_5`,
`C_7`, `W_5`, `K_{3,3}` and the Grötzsch graph rejected with the failing edge
printed, e.g.

```
PROBE F~~~w n=7 edges=21 chi=7 complete=yes double_critical=yes
PROBE JhdLA_gc?N_ n=11 edges=20 chi=4 complete=no double_critical=no first_edge_failing={0,1}(chi(G-x-y)>2)
```

The negatives are the informative half — they are `k`-critical graphs that are
not double-critical, so they exercise the distinction the scanner exists to make.
Flipping the sense of the double-criticality test breaks all ten lines, which is
what makes this a control rather than a smoke test.

### The controls, recomputed

C2, the four order-13 cells the source report closed:

```sh
for k in 8 9 10 11; do geng -q -c -d$((k+1)) 13 | ./dcscan -k $k -n 13 --tag c2; done   # 3 s
```

reproduces `controls/c2_n13_*.out` exactly, `fnv1a` included:

```
RESULT tag=c2 k=8 n=13 read=124380 generated=124380 kfree=114178 chi_eq_k=2543 split=2543 survivors=0 fnv1a=1eae0f5f364c1900
RESULT tag=c2 k=9 n=13 read=334 generated=334 kfree=269 chi_eq_k=11 split=11 survivors=0 fnv1a=31d7ca8c1afb7c44
RESULT tag=c2 k=10 n=13 read=7 generated=7 kfree=3 chi_eq_k=0 split=0 survivors=0 fnv1a=ee7f119b0b92d4c9
RESULT tag=c2 k=11 n=13 read=1 generated=1 kfree=0 chi_eq_k=0 split=0 survivors=0 fnv1a=6fe0ec64dbbddb89
```

and the largest class of the `≤ 12` census:

```sh
geng -q -c -d7 12 | ./dcscan -k 6 -n 12 --tag c1                     # 18 s
```

```
RESULT tag=c1 k=6 n=12 read=7808882 generated=7808882 kfree=4569560 chi_eq_k=1379838 split=1379838 survivors=0 fnv1a=f0cc4529ee6f9b26
```

matching the line in both `controls/c1_le12_*.out` files.

### The third implementation against the scanner

`refcheck.py` shares no code with `dcscan.c` and was written from the source
report's prose:

```sh
geng -q -c -d7 10 | python3 refcheck.py -k 6 -n 10 --tag py-6-10     # instant
geng -q -c -d8 11 | python3 refcheck.py -k 7 -n 11 --tag py-7-11
geng -q -c -d7 10 | ./dcscan -k 6 -n 10 --tag c-6-10
geng -q -c -d8 11 | ./dcscan -k 7 -n 11 --tag c-7-11
```

```
RESULT tag=py-6-10 k=6 n=10 generated=106 kfree=44 chi_eq_k=10 split=10 survivors=0
RESULT tag=py-7-11 k=7 n=11 generated=156 kfree=92 chi_eq_k=11 split=11 survivors=0
RESULT tag=c-6-10 k=6 n=10 read=106 generated=106 kfree=44 chi_eq_k=10 split=10 survivors=0 fnv1a=34a00afe335ca695
RESULT tag=c-7-11 k=7 n=11 read=156 generated=156 kfree=92 chi_eq_k=11 split=11 survivors=0 fnv1a=59f064f45e70752c
```

It also reaches one order-13 class, which is the useful one — a wholly separate
implementation agreeing with the scanner at the order the claim is about:

```sh
geng -q -c -d9 13 | python3 refcheck.py -k 8 -n 13 --tag py-n13       # 250 s
```

```
RESULT tag=py-n13 k=8 n=13 generated=124380 kfree=114178 chi_eq_k=2543 split=2543 survivors=0
```

matching `controls/refcheck_8_13.out`, and matching `dcscan`'s own C2 line for
`(8,13)` above in all five counts. `controls/c1_python_refcheck.out` carries the
six lower-order classes. `refcheck.py` is far too slow to reach `k = 6` or
`k = 7` at order 13, which is the honest limit of this instrument.

### The generator, on its own

Nothing of ours is involved in these, and the first is the number a sceptical
reader should attack first — everything at `(6,13)` is downstream of enumerating
that space correctly:

```sh
geng -q -c -d8 13 | wc -l          # 77,423,446   the whole (7,13) space, 96 s
geng -q -c -d7 13 0/1000 | wc -l   # 10,607,826   one shard of (6,13),      9 s
geng -q -c -d7 13 1/1000 | wc -l   #  9,044,744   the next shard,           8 s
```

Two ways to get a plausible wrong number rather than an error. **The degree flag
is `k+1`, not `k`**: Proposition 9 gives `δ ≥ k+1`, so `k = 6` is `-d7` and
`k = 7` is `-d8`; using `-dk` returns a larger, entirely correct-looking count of
the wrong universe. And **`res/mod` is 0-based**, so `0/1000` is the first shard.

That second point is also a discrepancy we would rather disclose than leave for a
referee to find: the source report states that its own `1/1000` shard of `(6,13)`
"produced 10,607,826 graphs", which is our `res=0`, not our `res=1`. Almost
certainly 1-based prose for the first shard — an eight-digit coincidence is not
credible — but the report's output files are 404, so it cannot be settled. It is
the kind of thing that looks like a disagreement when it is an indexing
convention.

### Re-running a whole cell

Possible, and honestly priced. `(7,13)` is minutes; `(6,13)` is hours.

```sh
# put a built geng in this directory first: both scripts call ./geng
./launch.sh 7 13 100 10 myruns     # (7,13): ~290 core-seconds
./harvest.sh myruns 7 13 100

./launch.sh 6 13 1000 12 myruns    # (6,13): ~11-13 core-hours; 66 min on 12 cores
./harvest.sh myruns 6 13 1000
```

`launch.sh` refuses to start if logs for that `(k,n)` already exist in the output
directory, so point it somewhere other than `runs/`. Neither full cell re-run was
performed for this deposit — the two full passes in `runs/` are the evidence, and
the shard-level checks above are what was re-run here.

## Where the trust sits

**`geng` is the enumeration oracle.** "Every graph on 13 vertices up to
isomorphism" rests on the standard correctness of nauty, built from source on
each host, and validated behaviourally rather than by an authenticated checksum
(`RUNS.md` §8). Reproducing a graph stream across nauty 2.8.8 and 2.9.3 tests
build- and version-independence; it does not test the correctness of the
underlying canonical-construction-path method.

**The candidate space rests on two cited theorems, not on this computation** —
Lemma 2 for the `K_k`-free restriction and Proposition 9 for `δ ≥ k+1`
(`RUNS.md` §2). The completeness of the census is conditional on both.

**The two production passes share one scanner source file.** A shared algorithmic
bug would survive both. The paired algorithms inside `dcscan.c` and the separate
`refcheck.py` cover that axis, but `refcheck.py` only reaches order-13 `k = 8`,
and both colouring algorithms in `dcscan.c` — and `refcheck.py`'s — share the
idea of canonicalising colour classes. That last axis is what the cross-audit
noted above addresses, and its evidence is not in this repository yet.

**The harness has two known weaknesses**, one of which has been observed to fire
under load. `RUNS.md` §9 states both, and neither affects the results here.

**Nothing is formally verified**, and this is not a proof claim.

## Provenance

Produced with Claude (Anthropic) under human direction and review, as part of a
verification-gated campaign on the Erdős problems; both new cells were computed
twice, and the pass that produced the result was not the pass that cleared it.
The second pass differs in architecture, in generator build, and in shard
modulus — chosen prime, so that the shard-coverage logic is exercised rather than
repeated — and it agrees in all five counts in both cells.

`geng` is part of nauty, by Brendan McKay and Adolfo Piperno, and is not
redistributed here. Everything else is MIT licensed. © 2026 The Bitter Lemma
project.
