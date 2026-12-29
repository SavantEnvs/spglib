/* Irreducible reciprocal mesh, stabilized mesh and BZ relocation on a fuzz-decoded cell and mesh. */
#include "fuzz_common.h"
#include "spglib.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    Rd r = {data, size};
    Cell c;
    if (rd_cell(&r, &c)) return -1;
    int mesh[3], shift[3];
    for (int i = 0; i < 3; i++) mesh[i] = 1 + rd_u8(&r) % 12;  /* bounded mesh keeps runs fast */
    uint8_t sh = rd_u8(&r);
    for (int i = 0; i < 3; i++) shift[i] = (sh >> i) & 1;
    int tr = (sh >> 3) & 1;
    double q[1][3];
    for (int i = 0; i < 3; i++) q[0][i] = rd_u8(&r) / 8.0;
    int total = mesh[0] * mesh[1] * mesh[2];
    int (*grid)[3] = malloc(sizeof(int[3]) * total);
    int *map = malloc(sizeof(int) * total);
    volatile long s = 0;
    int n = spg_get_ir_reciprocal_mesh(grid, map, mesh, shift, tr, c.lattice, c.position, c.types,
                                       c.num_atom, c.symprec);
    s += n;

    /* stabilized mesh with the real-space rotations of the cell's own symmetry */
    int max_size = c.num_atom * 48;
    int (*rot)[3][3] = malloc(sizeof(int[3][3]) * max_size);
    double (*trans)[3] = malloc(sizeof(double[3]) * max_size);
    int nrot = spg_get_symmetry(rot, trans, max_size, c.lattice, c.position, c.types, c.num_atom,
                                c.symprec);
    if (nrot > 0) {
        s += spg_get_stabilized_reciprocal_mesh(grid, map, mesh, shift, tr, nrot,
                                                (const int(*)[3][3])rot, 1,
                                                (const double(*)[3])q);
    }
    /* BZ relocation needs a reciprocal lattice; use the (transposed inverse) of the cell's lattice. */
    double det = c.lattice[0][0] * (c.lattice[1][1] * c.lattice[2][2] - c.lattice[1][2] * c.lattice[2][1]) -
                 c.lattice[0][1] * (c.lattice[1][0] * c.lattice[2][2] - c.lattice[1][2] * c.lattice[2][0]) +
                 c.lattice[0][2] * (c.lattice[1][0] * c.lattice[2][1] - c.lattice[1][1] * c.lattice[2][0]);
    if (n > 0 && fabs(det) > 1e-6) {
        double rec[3][3];
        const double (*L)[3] = (const double(*)[3])c.lattice;
        for (int i = 0; i < 3; i++) {
            int j = (i + 1) % 3, k = (i + 2) % 3;
            /* rows of rec = cross(L[j], L[k]) / det (reciprocal vectors without 2pi) */
            rec[i][0] = (L[j][1] * L[k][2] - L[j][2] * L[k][1]) / det;
            rec[i][1] = (L[j][2] * L[k][0] - L[j][0] * L[k][2]) / det;
            rec[i][2] = (L[j][0] * L[k][1] - L[j][1] * L[k][0]) / det;
        }
        /* spglib's documented size is (mesh+1)^3, which only holds for a reduced reciprocal lattice;
         * a fuzz lattice can need up to one entry per search-space image (125) of each grid point. */
        size_t bz_total = (size_t)125 * total;
        size_t map_total = (size_t)8 * total;
        int (*bz)[3] = malloc(sizeof(int[3]) * bz_total);
        int *bzmap = malloc(sizeof(int) * map_total);
        s += spg_relocate_BZ_grid_address(bz, bzmap, (const int(*)[3])grid, mesh, rec, shift);
        free(bz); free(bzmap);
    }
    (void)s;
    free(rot); free(trans); free(grid); free(map);
    return 0;
}
