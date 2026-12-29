/* spg_get_dataset / spgat_get_dataset_with_hall_number on a fuzz-decoded cell. */
#include "fuzz_common.h"
#include "spglib.h"

static long touch(SpglibDataset *d) {
    long s = d->spacegroup_number + d->hall_number + strlen(d->international_symbol) +
             strlen(d->hall_symbol) + strlen(d->choice) + strlen(d->pointgroup_symbol) +
             d->n_operations + d->n_atoms + d->n_std_atoms;
    for (int i = 0; i < d->n_operations; i++) s += d->rotations[i][0][0] + (long)d->translations[i][0];
    for (int i = 0; i < d->n_atoms; i++)
        s += d->wyckoffs[i] + d->equivalent_atoms[i] + d->crystallographic_orbits[i] +
             d->mapping_to_primitive[i] + strlen(d->site_symmetry_symbols[i]);
    for (int i = 0; i < d->n_std_atoms; i++) s += d->std_types[i] + d->std_mapping_to_primitive[i];
    return s;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    Rd r = {data, size};
    Cell c;
    if (rd_cell(&r, &c)) return -1;
    int hall = rd_u16(&r) % 531;  /* hall numbers are 1..530; 0 = default; keep in contract */
    int angle_sel = rd_u8(&r);
    double angle = angle_sel < 128 ? -1.0 : (angle_sel - 128) / 8.0;
    volatile long sink = 0;
    SpglibDataset *d = spg_get_dataset(c.lattice, c.position, c.types, c.num_atom, c.symprec);
    if (d) { sink += touch(d); spg_free_dataset(d); }
    d = spgat_get_dataset_with_hall_number(c.lattice, c.position, c.types, c.num_atom, hall,
                                           c.symprec, angle);
    if (d) { sink += touch(d); spg_free_dataset(d); }
    (void)sink;
    return 0;
}
