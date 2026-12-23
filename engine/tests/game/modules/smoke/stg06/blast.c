/* modules/stg06/blast.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/blast.c"

#include "src/smoke/smoke.h"

TEST(sky_deck_blast_create_level_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sky_deck_blast_create_level((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(sky_deck_blast_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sky_deck_blast_create((void *)&smoke_zeros, 1.0F, 0, 0);
    smoke_frames(60);
}

TEST(sky_deck_burst_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sky_deck_burst_create((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
