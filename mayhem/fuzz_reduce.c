/* spg_niggli_reduce / spg_delaunay_reduce on a fuzz-decoded lattice. */
#include "fuzz_common.h"
#include "spglib.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    Rd r = {data, size};
    Cell c;
    if (rd_cell(&r, &c)) return -1;
    double a[3][3], b[3][3];
    memcpy(a, c.lattice, sizeof a);
    memcpy(b, c.lattice, sizeof b);
    volatile double s = spg_niggli_reduce(a, c.symprec) + a[0][0];
    s += spg_delaunay_reduce(b, c.symprec) + b[0][0];
    (void)s;
    return 0;
}
