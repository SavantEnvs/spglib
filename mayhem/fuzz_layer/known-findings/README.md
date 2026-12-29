`crash-si-axis2`: a diamond-Si cell passed to `spg_get_layer_dataset` with aperiodic axis 2 (not a layer, but a valid call)
reads `change_of_centering_monocli[36]` out of bounds (`src/spacegroup.c:1240`, `match_hall_symbol_db_monocli_in_loop`, UBSan
array-bounds). Kept out of `testsuite/` because seeds are replayed on every run. Input format: `mayhem/fuzz_common.h`.
