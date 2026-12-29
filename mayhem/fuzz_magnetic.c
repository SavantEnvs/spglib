/* spg_get_magnetic_dataset / spg_get_symmetry_with_site_tensors on a fuzz-decoded cell + tensors. */
#include "fuzz_common.h"
#include "spglib.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    Rd r = {data, size};
    Cell c;
    if (rd_cell(&r, &c)) return -1;
    int rank = rd_u8(&r) % 2;     /* header: tensor_rank 0 (collinear) or 1 (vector) */
    int is_axial = rd_u8(&r) & 1;
    int tr = rd_u8(&r) & 1;
    int comp = rank == 0 ? 1 : 3;
    double tensors[MAXATOM * 3];
    for (int i = 0; i < c.num_atom * comp; i++) tensors[i] = (int8_t)rd_u8(&r) / 16.0;

    SpglibMagneticDataset *m = spg_get_magnetic_dataset(c.lattice, c.position, c.types, tensors,
                                                        rank, c.num_atom, is_axial, c.symprec);
    if (m) {
        volatile long s = m->uni_number + m->msg_type + m->hall_number + m->tensor_rank +
                          m->n_operations + m->n_atoms + m->n_std_atoms;
        for (int i = 0; i < m->n_operations; i++) s += m->rotations[i][0][0] + m->time_reversals[i];
        for (int i = 0; i < m->n_atoms; i++) s += m->equivalent_atoms[i];
        for (int i = 0; i < m->n_std_atoms; i++) s += m->std_types[i] + (long)m->std_positions[i][0];
        (void)s;
        spg_free_magnetic_dataset(m);
    }

    int max_size = c.num_atom * 96;
    int (*rot)[3][3] = malloc(sizeof(int[3][3]) * max_size);
    double (*tr_v)[3] = malloc(sizeof(double[3]) * max_size);
    int *flips = malloc(sizeof(int) * max_size);
    int eq[MAXATOM];
    double plat[3][3];
    int n = spg_get_symmetry_with_site_tensors(rot, tr_v, eq, plat, flips, max_size, c.lattice,
                                               c.position, c.types, tensors, rank, c.num_atom,
                                               tr, is_axial, c.symprec);
    volatile long s2 = n;
    for (int i = 0; i < n; i++) s2 += rot[i][0][0] + flips[i];
    (void)s2;
    free(rot); free(tr_v); free(flips);
    return 0;
}
