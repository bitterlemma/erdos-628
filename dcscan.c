/* dcscan — double-critical census scanner for Erdos problem #628, branch a=2.
 *
 * Reads graph6 on stdin (one graph per line), applies the filter chain of the
 * erdosproblemaday.com/report/628 methodology for a fixed (k,n):
 *
 *   universe : connected graphs with minimum degree >= k+1   (geng -c -d{k+1} n)
 *   step 1   : K_k-free?                       (two independent clique searches)
 *   step 2   : chi(G) == k exactly?            (two independent colouring algorithms)
 *   step 3   : for every edge xy, is G-{x,y} (k-2)-colourable?
 *              some edge not (k-2)-colourable  -> verified (2,k-1) split witness
 *              every edge (k-2)-colourable     -> noncomplete double-critical survivor
 *
 * Every colourability and clique predicate is decided twice, by algorithms that
 * share no code path; a disagreement aborts the run rather than being reported.
 *
 * Algorithm A (clique)  : lowest-vertex-first recursive clique search on G.
 * Algorithm B (clique)  : include/exclude dichotomy on a maximum-degree vertex,
 *                         searching for an independent k-set in the complement.
 * Algorithm A (colour)  : DSATUR branch and bound with first-use colour symmetry
 *                         breaking.
 * Algorithm B (colour)  : recursive cover of the vertex set by independent sets
 *                         (set-partition search), canonicalised on the lowest
 *                         remaining vertex.
 *
 * Vertices: n <= 15, adjacency held as uint16_t bitsets.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef uint16_t bs;

static int K;                 /* target chromatic number */
static int WANT_N;            /* expected order, 0 = accept any */
static int DO_COMPLEMENT;     /* input graphs are complements of the targets */

static bs gadj[16];           /* the graph under test */
static bs cadj[16];           /* its complement, on the same vertex set */
static int GN;

static unsigned long long n_read = 0, n_generated = 0, n_kfree = 0,
                          n_chik = 0, n_split = 0, n_survivor = 0;
static unsigned long long hash_fnv = 1469598103934665603ULL;

static void die(const char *msg, const char *g6)
{
    fprintf(stderr, "FATAL: %s (graph6 %s)\n", msg, g6 ? g6 : "?");
    exit(2);
}

/* ------------------------------------------------------------------ graph6 */

static int decode_g6(const char *s, bs *a, int *np)
{
    int n = (unsigned char)s[0] - 63;
    if (n < 1 || n > 15) return 0;
    for (int i = 0; i < 16; i++) a[i] = 0;
    const char *p = s + 1;
    unsigned cur = 0;
    int bitpos = 0;
    for (int j = 1; j < n; j++) {
        for (int i = 0; i < j; i++) {
            if (bitpos == 0) {
                if (*p < 63) return 0;
                cur = (unsigned)((unsigned char)(*p++) - 63);
                bitpos = 6;
            }
            bitpos--;
            if ((cur >> bitpos) & 1u) {
                a[i] |= (bs)1 << j;
                a[j] |= (bs)1 << i;
            }
        }
    }
    *np = n;
    return 1;
}

/* ------------------------------------------------------- clique algorithm A */

static int cliqueA(bs cand, int need)
{
    if (need == 0) return 1;
    if (__builtin_popcount(cand) < need) return 0;
    while (cand) {
        if (__builtin_popcount(cand) < need) return 0;
        int v = __builtin_ctz(cand);
        cand &= cand - 1;
        if (cliqueA(gadj[v] & cand, need - 1)) return 1;
    }
    return 0;
}

/* ------------------------------------------------------- clique algorithm B */
/* A K_need in G is an independent need-set in the complement.  Branch on a
 * vertex of maximum complement-degree, include-or-exclude. */

static int indsetB(bs cand, int need)
{
    if (need == 0) return 1;
    if (__builtin_popcount(cand) < need) return 0;

    int best = -1, bestd = -1;
    bs t = cand;
    while (t) {
        int v = __builtin_ctz(t);
        t &= t - 1;
        int d = __builtin_popcount(cadj[v] & cand);
        if (d > bestd) { bestd = d; best = v; }
    }
    if (bestd == 0) return 1;                 /* cand already independent */

    bs bbit = (bs)1 << best;
    if (indsetB(cand & ~cadj[best] & ~bbit, need - 1)) return 1;
    return indsetB(cand & ~bbit, need);
}

/* ---------------------------------------------------- colouring algorithm A */
/* DSATUR.  Vertex choice (max saturation, tie-break max uncoloured degree,
 * then lowest index) is invariant under permutation of colour names, so the
 * "colours only up to maxused+1" symmetry break is sound. */

static bs forb[16];

static int dsatur(bs uncoloured, int maxused, int c)
{
    if (!uncoloured) return 1;

    int bv = -1, bsat = -1, bdeg = -1;
    bs t = uncoloured;
    while (t) {
        int v = __builtin_ctz(t);
        t &= t - 1;
        int sat = __builtin_popcount(forb[v]);
        if (sat >= c) return 0;               /* v has no colour left */
        int deg = __builtin_popcount(gadj[v] & uncoloured);
        if (sat > bsat || (sat == bsat && deg > bdeg)) {
            bsat = sat; bdeg = deg; bv = v;
        }
    }

    int lim = maxused + 1;
    if (lim > c - 1) lim = c - 1;
    for (int cc = 0; cc <= lim; cc++) {
        if (forb[bv] & (1u << cc)) continue;
        bs changed = 0;
        bs t2 = gadj[bv] & uncoloured;
        while (t2) {
            int u = __builtin_ctz(t2);
            t2 &= t2 - 1;
            if (!(forb[u] & (1u << cc))) {
                forb[u] |= (bs)(1u << cc);
                changed |= (bs)1 << u;
            }
        }
        int nm = cc > maxused ? cc : maxused;
        if (dsatur(uncoloured & ~((bs)1 << bv), nm, c)) return 1;
        t2 = changed;
        while (t2) {
            int u = __builtin_ctz(t2);
            t2 &= t2 - 1;
            forb[u] &= (bs)~(1u << cc);
        }
    }
    return 0;
}

static int colourableA(bs vset, int c)
{
    if (c <= 0) return vset == 0;
    for (int i = 0; i < 16; i++) forb[i] = 0;
    return dsatur(vset, -1, c);
}

/* ---------------------------------------------------- colouring algorithm B */
/* Cover the vertex set by at most c independent sets.  The class containing the
 * lowest remaining vertex is chosen first, which removes the class-order
 * symmetry; independent sets are enumerated by include/exclude. */

static int coverB(bs rem, int cleft);

static int enum_is(bs rem, int cleft, bs cur, bs avail)
{
    if (!avail) return coverB(rem & ~cur, cleft - 1);
    int u = __builtin_ctz(avail);
    bs ubit = (bs)1 << u;
    if (enum_is(rem, cleft, cur | ubit, avail & ~gadj[u] & ~ubit)) return 1;
    return enum_is(rem, cleft, cur, avail & ~ubit);
}

static int coverB(bs rem, int cleft)
{
    if (!rem) return 1;
    if (cleft <= 0) return 0;
    if (__builtin_popcount(rem) > cleft * 15) return 0;
    int v = __builtin_ctz(rem);
    bs vbit = (bs)1 << v;
    return enum_is(rem, cleft, vbit, rem & ~gadj[v] & ~vbit);
}

/* --------------------------------------------------------- agreement gate */

static int agree_clique(bs vset, int need, const char *g6)
{
    int a = cliqueA(vset, need);
    int b = indsetB(vset, need);
    if (a != b) die("clique algorithms disagree", g6);
    return a;
}

static int agree_colour(bs vset, int c, const char *g6)
{
    int a = colourableA(vset, c);
    int b = coverB(vset, c);
    if (a != b) die("colouring algorithms disagree", g6);
    return a;
}

/* -------------------------------------------------------------------- main */

static int connected(bs vset)
{
    if (!vset) return 1;
    bs seen = (bs)1 << __builtin_ctz(vset);
    bs frontier = seen;
    while (frontier) {
        bs next = 0;
        bs t = frontier;
        while (t) {
            int v = __builtin_ctz(t);
            t &= t - 1;
            next |= gadj[v] & vset & ~seen;
        }
        seen |= next;
        frontier = next;
    }
    return seen == vset;
}

/* Probe mode: report the raw predicates for an arbitrary graph, bypassing the
 * universe filter.  Used by the planted controls, whose graphs (K_k above all)
 * deliberately fall outside the geng universe. */

static void probe(const char *g6)
{
    bs raw[16];
    int n;
    if (!decode_g6(g6, raw, &n)) die("bad graph6", g6);
    bs full = (bs)((1u << n) - 1u);
    for (int i = 0; i < n; i++) gadj[i] = raw[i];
    for (int i = 0; i < n; i++)
        cadj[i] = (bs)(~gadj[i] & full & ~((bs)1 << i));

    int chi = 0;
    for (int c = 1; c <= n; c++)
        if (agree_colour(full, c, g6)) { chi = c; break; }

    int edges = 0, complete = 1;
    for (int i = 0; i < n; i++) {
        edges += __builtin_popcount(gadj[i]);
        if (__builtin_popcount(gadj[i]) != n - 1) complete = 0;
    }
    edges /= 2;

    /* double-critical: chi(G)=chi and chi(G-{x,y}) = chi-2 for EVERY edge */
    int dc = (edges > 0);
    int firstbad_x = -1, firstbad_y = -1;
    for (int x = 0; x < n && dc; x++) {
        bs nb = gadj[x] & (bs)~((1u << (x + 1)) - 1u);
        while (nb) {
            int y = __builtin_ctz(nb);
            nb &= nb - 1;
            bs rem = (bs)(full & ~((bs)1 << x) & ~((bs)1 << y));
            if (!agree_colour(rem, chi - 2, g6)) {
                dc = 0; firstbad_x = x; firstbad_y = y;
                break;
            }
        }
    }

    printf("PROBE %s n=%d edges=%d chi=%d complete=%s double_critical=%s",
           g6, n, edges, chi, complete ? "yes" : "no", dc ? "yes" : "no");
    if (!dc && firstbad_x >= 0)
        printf(" first_edge_failing={%d,%d}(chi(G-x-y)>%d)", firstbad_x, firstbad_y, chi - 2);
    printf("\n");
}

int main(int argc, char **argv)
{
    const char *tag = "run";
    int probe_mode = 0;
    K = 0; WANT_N = 0; DO_COMPLEMENT = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-k") && i + 1 < argc) K = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-n") && i + 1 < argc) WANT_N = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--complement")) DO_COMPLEMENT = 1;
        else if (!strcmp(argv[i], "--probe")) probe_mode = 1;
        else if (!strcmp(argv[i], "--tag") && i + 1 < argc) tag = argv[++i];
        else { fprintf(stderr, "usage: dcscan -k K [-n N] [--complement] [--tag T] | --probe\n"); return 2; }
    }

    char line[256];
    bs raw[16];

    if (probe_mode) {
        while (fgets(line, sizeof line, stdin)) {
            char *e = line;
            while (*e && *e != '\n' && *e != '\r') e++;
            *e = 0;
            if (line[0]) probe(line);
        }
        return 0;
    }

    if (K < 3) { fprintf(stderr, "dcscan: -k K required, K >= 3\n"); return 2; }

    while (fgets(line, sizeof line, stdin)) {
        char *e = line;
        while (*e && *e != '\n' && *e != '\r') e++;
        *e = 0;
        if (line[0] == 0) continue;
        n_read++;

        /* FNV-1a over the graph stream as presented by the generator */
        for (char *p = line; *p; p++) {
            hash_fnv ^= (unsigned char)*p;
            hash_fnv *= 1099511628211ULL;
        }

        int n;
        if (!decode_g6(line, raw, &n)) die("bad graph6", line);
        if (WANT_N && n != WANT_N) die("unexpected order", line);
        GN = n;
        bs full = (bs)((1u << n) - 1u);

        if (DO_COMPLEMENT) {
            for (int i = 0; i < n; i++)
                gadj[i] = (bs)(~raw[i] & full & ~((bs)1 << i));
        } else {
            for (int i = 0; i < n; i++) gadj[i] = raw[i];
        }
        for (int i = 0; i < n; i++)
            cadj[i] = (bs)(~gadj[i] & full & ~((bs)1 << i));

        /* independent recheck of the universe conditions */
        for (int i = 0; i < n; i++)
            if (__builtin_popcount(gadj[i]) < K + 1) die("min degree below k+1", line);
        if (!connected(full)) die("graph not connected", line);
        n_generated++;

        if (agree_clique(full, K, line)) continue;      /* contains K_k */
        n_kfree++;

        if (agree_colour(full, K - 1, line)) continue;  /* chi <= k-1 */
        if (!agree_colour(full, K, line)) continue;     /* chi >= k+1 */
        n_chik++;

        int split = 0;
        for (int x = 0; x < n && !split; x++) {
            bs nb = gadj[x] & (bs)~((1u << (x + 1)) - 1u);
            while (nb) {
                int y = __builtin_ctz(nb);
                nb &= nb - 1;
                bs rem = (bs)(full & ~((bs)1 << x) & ~((bs)1 << y));
                if (!agree_colour(rem, K - 2, line)) { split = 1; break; }
            }
        }
        if (split) n_split++;
        else {
            n_survivor++;
            printf("SURVIVOR k=%d n=%d %s\n", K, n, line);
            fflush(stdout);
        }
    }

    printf("RESULT tag=%s k=%d n=%d read=%llu generated=%llu kfree=%llu "
           "chi_eq_k=%llu split=%llu survivors=%llu fnv1a=%016llx\n",
           tag, K, WANT_N, n_read, n_generated, n_kfree, n_chik,
           n_split, n_survivor, hash_fnv);
    return 0;
}
