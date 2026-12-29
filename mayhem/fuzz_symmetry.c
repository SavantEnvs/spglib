/* Symmetry search with collinear spin, then the symbol/point-group queries on the same cell. */
#include "fuzz_common.h"
#include "spglib.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    Rd r = {data, size};
    Cell c;
    if (rd_cell(&r, &c)) return -1;
    double spins[MAXATOM];
    for (int i = 0; i < c.num_atom; i++) spins[i] = (int8_t)rd_u8(&r) / 32.0;
    int max_size = c.num_atom * 48;
    int (*rot)[3][3] = malloc(sizeof(int[3][3]) * max_size);
    double (*tr)[3] = malloc(sizeof(double[3]) * max_size);
    int eq[MAXATOM];
    volatile long s = 0;
    int n = spg_get_symmetry_with_collinear_spin(rot, tr, eq, max_size, c.lattice, c.position,
                                                 c.types, spins, c.num_atom, c.symprec);
    s += n;
    if (n > 0) {
        char pg[6];
        int tm[3][3];
        s += spg_get_pointgroup(pg, tm, (const int(*)[3][3])rot, n);
    }
    char intl[11], sch[7];
    s += spg_get_international(intl, c.lattice, c.position, c.types, c.num_atom, c.symprec);
    s += spg_get_schoenflies(sch, c.lattice, c.position, c.types, c.num_atom, c.symprec);
    s += spg_get_multiplicity(c.lattice, c.position, c.types, c.num_atom, c.symprec);
    (void)s;
    free(rot); free(tr);
    return 0;
}
