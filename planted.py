#!/usr/bin/env python3
"""Emit graph6 for the planted control graphs of C3, with the answer we expect.

Positives (double-critical): the complete graphs K_3..K_7.  Complete graphs are
double-critical because deleting two adjacent vertices of K_k leaves K_{k-2}.

Negatives: k-critical graphs that are NOT double-critical.  Each is vertex
critical, so it exercises the distinction the scanner has to make -- a graph
that survives every weaker test but must still be rejected.
"""

import sys


def g6(n, edges):
    es = {(min(a, b), max(a, b)) for a, b in edges}
    bits = []
    for j in range(1, n):
        for i in range(j):
            bits.append(1 if (i, j) in es else 0)
    out = chr(n + 63)
    for p in range(0, len(bits), 6):
        chunk = bits[p:p + 6]
        chunk += [0] * (6 - len(chunk))
        v = 0
        for b in chunk:
            v = (v << 1) | b
        out += chr(v + 63)
    return out


def complete(k):
    return k, [(i, j) for i in range(k) for j in range(i + 1, k)]


def cycle(n):
    return n, [(i, (i + 1) % n) for i in range(n)]


def wheel(n):
    """C_n plus a dominating vertex n."""
    _, e = cycle(n)
    return n + 1, e + [(i, n) for i in range(n)]


def complete_bipartite(a, b):
    return a + b, [(i, a + j) for i in range(a) for j in range(b)]


def grotzsch():
    """Mycielskian of C5: 11 vertices, triangle-free, chi = 4, 4-critical."""
    n0 = 5
    edges = [(i, (i + 1) % 5) for i in range(5)]
    # u_i = 5+i copies, w = 10
    for i in range(5):
        for j in ((i + 1) % 5, (i - 1) % 5):
            edges.append((5 + i, j))
        edges.append((5 + i, 10))
    return 11, edges


CASES = [
    ("K_3", complete(3), True, "complete: chi=3, delete an edge's ends -> K_1"),
    ("K_4", complete(4), True, "complete: chi=4, delete an edge's ends -> K_2"),
    ("K_5", complete(5), True, "complete: chi=5, delete an edge's ends -> K_3"),
    ("K_6", complete(6), True, "complete: chi=6, delete an edge's ends -> K_4"),
    ("K_7", complete(7), True, "complete: chi=7, delete an edge's ends -> K_5"),
    ("C_5", cycle(5), False, "chi=3 and 3-critical, but C_5 minus two adjacent vertices is P_3, chi=2 not 1"),
    ("C_7", cycle(7), False, "chi=3 and 3-critical, but leaves P_5, chi=2 not 1"),
    ("W_5 (C_5 + dominating vertex)", wheel(5), False, "chi=4 and 4-critical, but not double-critical"),
    ("K_{3,3}", complete_bipartite(3, 3), False, "chi=2; deleting two adjacent vertices leaves a nonempty graph, chi=2 not 0"),
    ("Grotzsch", grotzsch(), False, "chi=4 and 4-critical, triangle-free, not double-critical"),
]


def main():
    if "--list" in sys.argv:
        for name, (n, e), expect, why in CASES:
            print("%-30s %-12s expect double_critical=%-3s  %s"
                  % (name, g6(n, e), "yes" if expect else "no", why))
    else:
        for _, (n, e), _, _ in CASES:
            print(g6(n, e))


if __name__ == "__main__":
    main()
