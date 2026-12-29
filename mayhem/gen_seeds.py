#!/usr/bin/env python3
"""Regenerates mayhem/<target>/testsuite/* seeds in the harnesses' input encoding (see fuzz_common.h)."""
import os, struct, math

def cell(symprec_byte, lat, atoms):
    b = bytes([symprec_byte, len(atoms)])
    b += b"".join(struct.pack("<h", int(round(v * 2048))) for row in lat for v in row)
    for pos, t in atoms:
        b += b"".join(struct.pack("<H", int(round((x + 1) * 8192)) & 0xFFFF) for x in pos) + bytes([t - 1])
    return b

def cub(a): return [[a, 0, 0], [0, a, 0], [0, 0, a]]
CELLS = {
    "si": cell(51, [[0, 2.715, 2.715], [2.715, 0, 2.715], [2.715, 2.715, 0]], [((0, 0, 0), 1), ((.25, .25, .25), 1)]),
    "nacl": cell(51, cub(5.6), [((0, 0, 0), 1), ((.5, 0, 0), 2), ((0, .5, 0), 1), ((0, 0, .5), 2)] ),
    "rutile": cell(51, [[4, 0, 0], [0, 4, 0], [0, 0, 3]],
                   [((0, 0, 0), 1), ((.5, .5, .5), 1), ((.3, .3, 0), 2), ((.7, .7, 0), 2), ((.2, .8, .5), 2), ((.8, .2, .5), 2)]),
    "hcp": cell(51, [[3.2, 0, 0], [-1.6, 2.771, 0], [0, 0, 5.2]], [((1 / 3, 2 / 3, .25), 1), ((2 / 3, 1 / 3, .75), 1)]),
    "slab": cell(51, [[3, 0, 0], [0, 3, 0], [0, 0, 12]], [((0, 0, .4), 1), ((.5, .5, .5), 2), ((0, 0, .6), 1)]),
}
rng = lambda n, k: bytes((i * 37 + k * 11) % 251 for i in range(n))
TAILS = {
    "fuzz_dataset": lambda n, k: struct.pack("<H", [0, 225, 523, 1, 400][k % 5]) + bytes([0 if k % 2 else 200]),
    "fuzz_magnetic": lambda n, k: bytes([k % 2, k % 2, 1 - k % 2]) + bytes([(0, 16, 240, 0, 16, 240)[i % 6] for i in range(n * 3)]),
    "fuzz_layer": lambda n, k: bytes([2]),
    "fuzz_standardize": lambda n, k: bytes([k % 2, (k // 2) % 2, k % 3]),
    "fuzz_reduce": lambda n, k: b"",
    "fuzz_kpoint": lambda n, k: bytes([3, 3, 3 + k % 3, 0b1000 | (k & 7), 0, 4, 4]),
    "fuzz_symmetry": lambda n, k: bytes([(0, 32, 224, 0)[i % 4] for i in range(n)]),
}
root = os.path.dirname(os.path.abspath(__file__))
for t, f in TAILS.items():
    d = os.path.join(root, t, "testsuite"); os.makedirs(d, exist_ok=True)
    for k, (name, c) in enumerate(CELLS.items()):
        if t == "fuzz_layer" and name == "si": continue  # crashes spglib, kept in known-findings/
        open(os.path.join(d, name), "wb").write(c + f(c[1], k))
d = os.path.join(root, "fuzz_database", "testsuite"); os.makedirs(d, exist_ok=True)
for k, (h, u) in enumerate([(1, 1), (2, 3), (221, 156), (523, 1000), (430, 1651), (530, 1)]):
    open(os.path.join(d, "db%d" % k), "wb").write(struct.pack("<HHHBB", h, u, 1 + k, k * 7, 51) + bytes([5]) + rng(60, k))
