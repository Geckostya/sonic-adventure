/* the 64 bytes that start the US release's DSG32, ahead of njGlobal.c's unit
 * matrix, which no word points at and no JP object has: two rows of four
 * ones and four zeros. data of an object no source holds would build the
 * same */
#include <ninja.h>

static Float us_nj_dsg32_8c67c600[16] = {
    1.0F, 1.0F, 1.0F, 1.0F, 0.0F, 0.0F, 0.0F, 0.0F,
    1.0F, 1.0F, 1.0F, 1.0F, 0.0F, 0.0F, 0.0F, 0.0F,
};
