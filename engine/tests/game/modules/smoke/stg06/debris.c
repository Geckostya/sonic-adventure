/* modules/stg06/debris.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/debris.c"

#include "src/smoke/smoke.h"

TEST(sky_deck_hop_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sky_deck_hop(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(sky_deck_debris_create_runs)
{
    smoke_boot();
    sky_deck_debris_create((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sky_deck_whirl_create_runs)
{
    smoke_boot();
    sky_deck_whirl_create((void *)&smoke_zeros, 1.0F, 1.0F, 0, 1, 1.0F);
    smoke_frames(60);
}
