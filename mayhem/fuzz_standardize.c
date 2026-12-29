/* spg_standardize_cell / spg_find_primitive / spg_refine_cell on a fuzz-decoded cell. */
#include "fuzz_common.h"
#include "spglib.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    Rd r = {data, size};
    Cell c;
    if (rd_cell(&r, &c)) return -1;
    int to_prim = rd_u8(&r) & 1, no_ideal = rd_u8(&r) & 1;
    int mode = rd_u8(&r) % 3;
    /* header: output arrays need 4x the input size */
    double lat[3][3];
    double (*pos)[3] = malloc(sizeof(double[3]) * c.num_atom * 4);
    int *types = malloc(sizeof(int) * c.num_atom * 4);
    memcpy(lat, c.lattice, sizeof lat);
    memcpy(pos, c.position, sizeof(double[3]) * c.num_atom);
    memcpy(types, c.types, sizeof(int) * c.num_atom);
    int n;
    if (mode == 0) n = spg_standardize_cell(lat, pos, types, c.num_atom, to_prim, no_ideal, c.symprec);
    else if (mode == 1) n = spg_find_primitive(lat, pos, types, c.num_atom, c.symprec);
    else n = spg_refine_cell(lat, pos, types, c.num_atom, c.symprec);
    volatile double s = n;
    for (int i = 0; i < n; i++) s += pos[i][0] + types[i];
    (void)s;
    free(pos); free(types);
    return 0;
}
