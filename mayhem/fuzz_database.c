/* Space-group database lookups by fuzz-chosen hall / UNI numbers, and symmetry-operation lookups. */
#include "fuzz_common.h"
#include "spglib.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    Rd r = {data, size};
    if (size < 8) return -1;
    int hall = rd_u16(&r) % 600;   /* valid 1..530; the lookups report out-of-range numbers as errors */
    int uni = rd_u16(&r) % 1700;   /* valid 1..1651 */
    int hall2 = rd_u16(&r) % 600;
    int keep = rd_u8(&r);
    double symprec = 1e-5 * pow(10.0, rd_u8(&r) / 51.0);
    volatile long s = 0;

    int rot[192][3][3];
    double tr[192][3];
    int n = spg_get_symmetry_from_database(rot, tr, hall);
    s += n;
    SpglibSpacegroupType t = spg_get_spacegroup_type(hall);
    s += t.number + strlen(t.international_short) + strlen(t.choice);
    if (n > 0) {
        int m = 1 + keep % n;  /* a prefix of a real group: exercises the lookup on subgroups too */
        s += spg_get_hall_number_from_symmetry((const int(*)[3][3])rot, (const double(*)[3])tr, m, symprec);
        double lat[3][3] = {{4, 0, 0}, {0, 4, 0}, {0, 0, 4}};
        SpglibSpacegroupType u = spg_get_spacegroup_type_from_symmetry(
            (const int(*)[3][3])rot, (const double(*)[3])tr, m, lat, symprec);
        s += u.number;
        char sym[6];
        int tm[3][3];
        s += spg_get_pointgroup(sym, tm, (const int(*)[3][3])rot, m);
    }

    int mrot[384][3][3];
    double mtr[384][3];
    int mtrev[384];
    s += spg_get_magnetic_symmetry_from_database(mrot, mtr, mtrev, uni, hall2);
    SpglibMagneticSpacegroupType mt = spg_get_magnetic_spacegroup_type(uni);
    s += mt.number + mt.type + strlen(mt.bns_number);

    (void)s;
    return 0;
}
