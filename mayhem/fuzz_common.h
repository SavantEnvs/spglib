/* Shared input decoding for the spglib harnesses.
 *
 * spglib has no file parser: its untrusted input is the numeric cell passed to the public C API. Every
 * harness decodes the same prefix, so one seed cell works for all targets:
 *   byte 0      symprec selector (1e-5 .. 1, log scale)
 *   byte 1      number of atoms, 1..MAXATOM (0 or more than MAXATOM: rejected)
 *   18 bytes    lattice: 9 x int16 little endian, / 2048  (range +-16)
 *   5 bytes/atom position: 3 x uint16 / 8192 - 1 (range [-1, 7)), type: 1 byte (1..8)
 * Anything after that is the target's own tail.
 */
#ifndef FUZZ_COMMON_H
#define FUZZ_COMMON_H
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MAXATOM 16

typedef struct {
    const uint8_t *p;
    size_t left;
} Rd;

static inline uint8_t rd_u8(Rd *r) {
    if (r->left == 0) return 0;
    r->left--;
    return *r->p++;
}
static inline uint16_t rd_u16(Rd *r) {
    uint16_t lo = rd_u8(r);
    uint16_t hi = rd_u8(r);
    return (uint16_t)(lo | (hi << 8));
}

typedef struct {
    double symprec;
    int num_atom;
    double lattice[3][3];
    double position[MAXATOM][3];
    int types[MAXATOM];
} Cell;

/* 0 on success, -1 when the input is too short or the atom count is out of range. */
static inline int rd_cell(Rd *r, Cell *c) {
    if (r->left < 2 + 18 + 5) return -1;
    c->symprec = 1e-5 * pow(10.0, rd_u8(r) / 51.0);
    c->num_atom = rd_u8(r);
    if (c->num_atom < 1 || c->num_atom > MAXATOM) return -1;
    if (r->left < 18 + 5 * (size_t)c->num_atom) return -1;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            c->lattice[i][j] = (int16_t)rd_u16(r) / 2048.0;
    for (int i = 0; i < c->num_atom; i++) {
        for (int j = 0; j < 3; j++) c->position[i][j] = rd_u16(r) / 8192.0 - 1.0;
        c->types[i] = 1 + rd_u8(r) % 8;
    }
    return 0;
}
#endif
