/* modules/b_e101_r/blast.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101_r/blast.c"

#include "src/smoke/smoke.h"

TEST(e101_mk2_blast_create_runs)
{
    smoke_boot();
    e101_mk2_blast_create((void *)&smoke_zeros);
    smoke_frames(60);
}
