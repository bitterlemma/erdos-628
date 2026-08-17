#!/usr/bin/env python3
"""Independent reference implementation of the #628 double-critical filter.

Deliberately written against the report's prose rather than against dcscan.c:
chromatic number comes from an exhaustive set-partition search over independent
sets, cliques from itertools.combinations.  Slow, so it is used only on the
low-order control classes, where it must reproduce the C census exactly.

Reads graph6 on stdin, same options as dcscan, prints a RESULT line in the
same shape.
"""

import sys
from itertools import combinations


def decode_g6(s):
    n = ord(s[0]) - 63
    bits = []
    for ch in s[1:]:
        v = ord(ch) - 63
        bits.extend((v >> b) & 1 for b in range(5, -1, -1))
    adj = [set() for _ in range(n)]
    idx = 0
    for j in range(1, n):
        for i in range(j):
            if bits[idx]:
                adj[i].add(j)
                adj[j].add(i)
            idx += 1
    return n, adj


def has_clique(n, adj, size, verts=None):
    verts = range(n) if verts is None else verts
    for c in combinations(verts, size):
        if all(b in adj[a] for a, b in combinations(c, 2)):
            return True
    return False


def colourable(adj, verts, c):
    """Can `verts` be covered by at most c independent sets?"""
    verts = frozenset(verts)
    if not verts:
        return True
    if c <= 0:
        return False
    return _cover(adj, verts, c)


def _cover(adj, rem, c):
    if not rem:
        return True
    if c == 0:
        return False
    v = min(rem)
    others = sorted(rem - {v} - adj[v])
    # every independent set inside rem containing v
    for r in range(len(others), -1, -1):
        for extra in combinations(others, r):
            if all(b not in adj[a] for a, b in combinations(extra, 2)):
                cls = frozenset(extra) | {v}
                if _cover(adj, rem - cls, c - 1):
                    return True
    return False


def chromatic(adj, verts):
    verts = frozenset(verts)
    for c in range(0, len(verts) + 1):
        if colourable(adj, verts, c):
            return c
    return len(verts)


def main():
    k = None
    want_n = None
    tag = "ref"
    args = sys.argv[1:]
    i = 0
    while i < len(args):
        if args[i] == "-k":
            i += 1
            k = int(args[i])
        elif args[i] == "-n":
            i += 1
            want_n = int(args[i])
        elif args[i] == "--tag":
            i += 1
            tag = args[i]
        else:
            sys.exit("usage: refcheck.py -k K [-n N] [--tag T]")
        i += 1
    if k is None:
        sys.exit("refcheck.py: -k required")

    generated = kfree = chik = split = survivors = 0

    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        n, adj = decode_g6(line)
        if want_n is not None and n != want_n:
            sys.exit("unexpected order %d" % n)
        if min(len(a) for a in adj) < k + 1:
            sys.exit("min degree below k+1: %s" % line)
        generated += 1

        if has_clique(n, adj, k):
            continue
        kfree += 1

        verts = set(range(n))
        if chromatic(adj, verts) != k:
            continue
        chik += 1

        edges = [(x, y) for x in range(n) for y in adj[x] if x < y]
        found_split = False
        for x, y in edges:
            if not colourable(adj, verts - {x, y}, k - 2):
                found_split = True
                break
        if found_split:
            split += 1
        else:
            survivors += 1
            print("SURVIVOR k=%d n=%d %s" % (k, n, line))

    print("RESULT tag=%s k=%d n=%s generated=%d kfree=%d chi_eq_k=%d "
          "split=%d survivors=%d"
          % (tag, k, want_n, generated, kfree, chik, split, survivors))


if __name__ == "__main__":
    main()
