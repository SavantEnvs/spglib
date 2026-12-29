/* spg_get_layer_dataset (layer groups) on a fuzz-decoded cell and aperiodic axis. */
#include "fuzz_common.h"
#include "spglib.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    Rd r = {data, size};
    Cell c;
    if (rd_cell(&r, &c)) return -1;
    int axis = rd_u8(&r) % 3;  /* header: aperiodic_axis is 0, 1 or 2 */
    SpglibDataset *d = spg_get_layer_dataset(c.lattice, c.position, c.types, c.num_atom, axis, c.symprec);
    if (d) {
        volatile long s = d->spacegroup_number + d->hall_number + strlen(d->international_symbol) +
                          d->n_operations + d->n_std_atoms;
        for (int i = 0; i < d->n_operations; i++) s += d->rotations[i][0][0];
        for (int i = 0; i < d->n_atoms; i++) s += d->wyckoffs[i] + d->equivalent_atoms[i];
        (void)s;
        spg_free_dataset(d);
    }
    return 0;
}
