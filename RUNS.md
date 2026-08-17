# RUNS.md — definitions, commands, and the shard scheme

This file is the operational companion to `README.md`. It fixes the definitions
the counts are counts *of*, gives the exact commands that produced the logs in
`runs/`, and documents the sharding well enough that any row of any log can be
regenerated on its own.

## 1. Definitions

`G` is a finite simple graph, `χ` its chromatic number, `δ` its minimum degree.

* `G` is **`k`-chromatic** if `χ(G) = k`.
* `G` is **double-critical** if `χ(G) = k` and `χ(G − {x,y}) = k − 2` for
  **every** edge `xy`. (Every complete graph is double-critical: deleting the
  two ends of an edge of `K_k` leaves `K_{k−2}`.)
* `G` is **`(2,k−1)`-splittable** if its vertices contain two disjoint sets
  spanning subgraphs of chromatic number `≥ 2` and `≥ k−1`.

The **Double-Critical Graph Conjecture** is that every double-critical
`k`-chromatic graph is `K_k` — equivalently, that no *noncomplete* one exists.
It is the `a = 2` case of Erdős–Lovász Tihany, and it is known for `k ≤ 5`.

A **survivor**, in every log in this repository, is a noncomplete double-critical
`k`-chromatic graph on `n` vertices: a counterexample candidate. Every count of
survivors here is zero.

## 2. The candidate space, and what it rests on

The census does not scan all graphs on `n` vertices. It scans

```
connected graphs on n vertices with δ ≥ k+1        geng -q -c -d{k+1} n
```

and then filters. Two cited results license that restriction, and neither is
verified by anything in this repository:

* **`K_k`-free.** A double-critical `k`-chromatic graph containing `K_k` is
  `K_k`, so a noncomplete one is `K_k`-free. This is Lemma 2 of the source
  report's reduction, which "Prior work" in `README.md` identifies and links.
* **`δ ≥ k+1`.** For a noncomplete double-critical `k`-chromatic graph with
  `k ≥ 6`, every vertex has at least `k+1` neighbours — Kawarabayashi, Pedersen
  and Toft, *Double-critical graphs and complete minors*,
  [arXiv:0810.3133](https://arxiv.org/abs/0810.3133), Proposition 9. Hence such
  a graph has at least `k+2` vertices, so at `n = 13` only `6 ≤ k ≤ 11` needs
  scanning at all.

Completeness of the census is conditional on both, and nothing in this
repository lifts that condition — see "Where the trust sits" in `README.md`.

**Connectivity is not an extra assumption at these parameters.** With `δ ≥ k+1`
every component has at least `k+2` vertices, so a disconnected graph in this
universe needs `2(k+2) ≥ 16 > 13` vertices. The `-c` flag discards nothing at
`n = 13`; it is in the command because the published statement carries the word.

## 3. The pipeline

```
geng -q -c -d{k+1} n [res/mod]  |  dcscan -k K -n N --tag TAG
```

`dcscan` reads graph6 on stdin and, for each graph, re-derives the universe
conditions itself — minimum degree `≥ k+1`, connectedness — rather than trusting
the generator flags. It then applies, in order:

1. **`K_k`-free?** If `G` contains `K_k`, drop it.
2. **`χ(G) = k` exactly?** i.e. not `(k−1)`-colourable, and `k`-colourable.
3. **For every edge `xy`, is `G − {x,y}` `(k−2)`-colourable?** One edge that is
   *not* is a verified `(2,k−1)` split witness, and the graph is counted as
   `split`. If every edge is, the graph is a **survivor** and its graph6 string
   is printed on a `SURVIVOR` line.

### Paired algorithms

Every predicate that can move a count is decided twice, by two algorithms
sharing no code path. A disagreement calls `die()`, which prints `FATAL` and
exits 2 — aborting the worker rather than being averaged into a total.

| predicate | algorithm A | algorithm B |
|---|---|---|
| contains `K_k` | lowest-vertex-first recursive clique search on `G` | include/exclude dichotomy on a maximum-degree vertex, searching for an independent `k`-set in the complement |
| `c`-colourable | DSATUR branch and bound, first-use colour symmetry breaking | recursive cover of the vertex set by independent sets, canonicalised on the lowest remaining vertex |

The two colouring algorithms share no code, but they do share an *idea*: both
prune by canonicalising colour classes. `refcheck.py` anchors on `min(rem)`, so
it shares that idea a third time. Nothing in this repository closes that axis;
"Where the trust sits" in `README.md` says so plainly rather than leaving it
implied by the phrase "share no code path".

### Probe mode

`dcscan --probe` reports the raw predicates for an arbitrary graph and bypasses
the universe filter entirely. The planted controls need it: `K_k` has
`δ = k−1 < k+1`, so it falls outside the `geng` universe and could not otherwise
be tested.

## 4. Output format

One `RESULT` line per shard, on the worker's own log:

```
RESULT tag=k6n13r0m1000 k=6 n=13 read=10607826 generated=10607826 kfree=7040329 \
       chi_eq_k=1979533 split=1979533 survivors=0 fnv1a=3dda8932b4d30763
```

| field | meaning |
|---|---|
| `tag` | `k{K}n{N}r{res}m{mod}` — the shard's identity |
| `read` | graph6 lines consumed |
| `generated` | graphs that passed `dcscan`'s own re-derivation of the universe conditions |
| `kfree` | of those, the `K_k`-free ones |
| `chi_eq_k` | of those, the ones with `χ = k` exactly |
| `split` | of those, the ones with a verified `(2,k−1)` split witness |
| `survivors` | of those, the ones with none — the counterexample candidates |
| `fnv1a` | FNV-1a hash of the exact graph6 byte stream the generator fed in, in order |

`read == generated` on every line of every log, because a graph failing the
re-derivation aborts rather than being skipped. `chi_eq_k == split + survivors`
by construction. Both invariants hold on all 2,194 `RESULT` lines here.

The `fnv1a` field is what makes a shard reproducible rather than merely
recountable: it fixes the enumeration itself, graph for graph and in order, not
just the six numbers derived from it.

Workers also write `START` (one per worker) and `DONE` (one per worker, only on
clean completion), and `ABORT shard=… rc=…` if `dcscan` exits nonzero. There are
no `ABORT`, `FATAL` or `SURVIVOR` lines anywhere in `runs/`.

The `host=` field on each `START` line has been replaced with a machine label
(`x86_64-host`, `arm64-host`) before publication. That substitution is the only
edit made to any log in this repository; the `RESULT` lines are byte-for-byte as
written by `dcscan`.

## 5. The shard scheme

`geng`'s `res/mod` argument splits the enumeration into `mod` disjoint classes.
Two properties of it matter and both have caught people out:

* **It is 0-based.** `0/1000` is the first shard. `geng -q -c -d7 13 0/1000`
  gives 10,607,826 graphs; `1/1000` gives 9,044,744.
* **It is nowhere near balanced.** At mod 1,000,000 on the `(6,13)` universe,
  residue 1 holds 5,644 graphs, residue 777,777 holds 2,505, residue 999,999
  holds 16,329, and residue 500,000 holds **zero**. Extrapolating a cell size
  from one shard is unreliable in both directions.

`runner.sh K N MOD W NW OUT` is one worker: it takes shards `W, W+NW, W+2NW, …`
and appends one `RESULT` line per shard to its own log, so an interrupted run is
still exactly harvestable. `launch.sh K N MOD NW OUT` detaches `NW` of them and
refuses to start if logs for that `(k,n)` already exist in `OUT` — a second run
appending to the same logs would double-count shards.

The per-worker command, exactly as executed:

```sh
./geng -q -c -d$((K+1)) "$N" "$r/$MOD" 2>/dev/null | ./dcscan -k "$K" -n "$N" --tag "k${K}n${N}r${r}m${MOD}"
```

Both scripts expect `geng` and `dcscan` in the working directory.

## 6. The four passes

Each cell was computed twice: different architecture, separately built `geng` and
`dcscan`, and a **different shard modulus** — prime in the second pass, so the
candidate space is cut differently and the shard-coverage logic is actually
exercised rather than repeated.

| cell | pass | logs | arch | nauty | modulus | workers | wall |
|---|---|---|---|---|---|---|---|
| `(7,13)` | A | `runs/x86_64/k7-n13-w*.log` | x86_64 | 2.8.8, built from source | 100 | 10 | 20 s |
| `(7,13)` | B | `runs/arm64/k7-n13-w*.log` | arm64 | 2.8.8, built from source | **97** | 10 | 11 s |
| `(6,13)` | A | `runs/x86_64/k6-n13-w*.log` | x86_64 | 2.8.8, built from source | 1000 | 12 | 66 min |
| `(6,13)` | B | `runs/arm64/k6-n13-w*.log` | arm64 | 2.8.8, built from source | **997** | 11 | 37 min |

Start and end timestamps are on the `START` and `DONE` lines of the logs
themselves. `(7,13)` cost 291 core-seconds in pass A and 132 in pass B; `(6,13)`
ran at roughly 3.5 µs per graph per core in pass A.

All five counts agree exactly between the two passes of each cell:

| `(k,n)` | generated | `K_k`-free | `χ = k` | `(2,k−1)`-splittable | survivors |
|---|---|---|---|---|---|
| `(7,13)` | 77,423,446 | 68,389,280 | 5,332,525 | 5,332,525 | **0** |
| `(6,13)` | 12,371,706,156 | 8,036,464,642 | 2,468,617,015 | 2,468,617,015 | **0** |

The two passes of a cell use different moduli, so their per-shard `fnv1a` hashes
are not comparable to each other. Hash-level agreement between builds is
established on the control classes instead, where all three `geng` builds were
run over the same undivided class — and, shard for shard, by the check in
`README.md` under "Reproduce a shipped shard exactly".

## 7. Controls

All three ran before either novel cell.

**C1 — the census through 12 vertices**, which Kriesell and Pedersen (DMTCS,
2015) settled with Sage and `geng`, and which the source report also carries.
Reproduced cell for cell; `controls/c1_le12_*.out`. Aggregated by `k`:

| `k` | orders | generated | `K_k`-free | `χ = k` | split | survivors |
|---|---|---|---|---|---|---|
| 6 | 8–12 | 7,819,940 | 4,574,763 | 1,381,408 | 1,381,408 | 0 |
| 7 | 9–12 | 36,490 | 27,939 | 2,253 | 2,253 | 0 |
| 8 | 10–12 | 239 | 169 | 11 | 11 | 0 |
| 9 | 11–12 | 8 | 3 | 0 | 0 | 0 |
| 10 | 12 | 1 | 0 | 0 | 0 | 0 |

The largest single class, `(6,12)`, gives `generated=7808882 kfree=4569560
chi_eq_k=1379838`, matching the report's separately quoted figures.

**C2 — the report's closed order-13 cells**, all four, `controls/c2_n13_*.out`:

| `k` | generated | `K_k`-free | `χ = k` | split | survivors |
|---|---|---|---|---|---|
| 8 | 124,380 | 114,178 | 2,543 | 2,543 | 0 |
| 9 | 334 | 269 | 11 | 11 | 0 |
| 10 | 7 | 3 | 0 | 0 | 0 |
| 11 | 1 | 0 | 0 | 0 | 0 |

**C3 — planted positives and negatives**, `planted.py | dcscan --probe`. The
positives are `K_3 … K_7`, which are genuinely double-critical. The negatives
are the informative half: they are `k`-**critical** graphs that are nonetheless
*not* double-critical, which is exactly the distinction the scanner has to make.
`C_5`, `C_7`, `W_5`, `K_{3,3}` and the Grötzsch graph, each rejected with the
failing edge printed. 10/10 against `planted.py --list`.

This control can fail: flipping the sense of the step-3 test breaks all ten
lines. That is what makes it a control rather than a smoke test.

**Third implementation.** `refcheck.py` was written against the source report's
prose rather than against `dcscan.c` — chromatic number by exhaustive
set-partition search, cliques by `itertools.combinations`. It agrees exactly on
`(6,10)`, `(6,11)`, `(7,11)`, `(7,12)`, `(8,12)`, `(9,12)`
(`controls/c1_python_refcheck.out`) and on the order-13 class `(8,13)`
(`controls/refcheck_8_13.out`). It is too slow to reach either novel cell.

## 8. nauty

`geng` is nauty's graph generator and is the enumeration oracle for everything
here. No copy of nauty is included in this repository; it is Brendan McKay and
Adolfo Piperno's, distributed on its own terms.

The two production passes used **nauty 2.8.8**, built from source on each host:

```
https://users.cecs.anu.edu.au/~bdm/nauty/nauty2_8_8.tar.gz
sha256  159d2156810a6bb240410cd61eb641add85088d9f15c888cdaa37b8681f929ce
build   ./configure && make -j8 geng
```

That tarball came from the ANU page rather than the canonical distribution host
`pallini.di.uniroma1.it`, which was serving an **expired TLS certificate**. The
sha256 above is recorded, not independently authenticated — there was no trusted
channel to check it against. The binaries are therefore validated
*behaviourally* instead:

* each reproduces the known count of 853 connected graphs on 7 vertices;
* all three builds emit byte-identical graph streams — identical `fnv1a` values —
  on every class where the streams are comparable.

The control transcripts named `*_nauty293.out` were produced with a packaged
**nauty 2.9.3** on arm64, a different release from the 2.8.8 of the production
passes. Agreement across two nauty *versions*, not merely two builds of one
version, is the stronger form of that check.

## 9. Two limitations of this harness

Neither affects the results in this repository — the two passes at different
moduli agree exactly, and the invariants of §4 hold on all 2,194 `RESULT` lines
— but both matter to anyone re-running, and the first has been observed to fire.

**No `pipefail` on the generator.** `runner.sh` runs `geng … 2>/dev/null |
./dcscan …`, and POSIX `sh` takes `$?` from the last element of a pipeline only.
A `geng` that died mid-shard would close the pipe, `dcscan` would see a clean
EOF, and the worker would record a `RESULT` line with silently truncated counts
and exit 0 — which `harvest.sh` would then count toward a `COMPLETE` total.
`geng`'s own stderr is discarded, so there would be no trace. We have since seen
this fire under heavy parallel load on an unrelated re-run, so it is not
hypothetical. To close it, compare each shard's `read=` against an independent
`geng -u` count for the same `res/mod`, or run the workers under a shell with
`set -o pipefail`.

**`harvest.sh` trusts its own arguments.** Called with a missing or non-numeric
`MOD` it prints `STATUS: COMPLETE` over zero shards and zero totals. Check that
the shard count it reports is the one you expected before reading the totals
underneath it.
