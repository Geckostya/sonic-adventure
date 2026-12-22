/* modules/b_e101_r/defeat_blast.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101_r/defeat_blast.c"

#include "src/smoke/smoke.h"

TEST(e101_mk2_defeat_blast_scatter_runs)
{
    smoke_boot();
    e101_mk2_defeat_blast_scatter((void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(e101_mk2_defeat_blast_create_runs)
{
    smoke_boot();
    e101_mk2_defeat_blast_create((void *)&smoke_zeros);
    smoke_frames(60);
}
