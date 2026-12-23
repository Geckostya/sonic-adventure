/* modules/stg06/sparks.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/sparks.c"

#include "src/smoke/smoke.h"

TEST(sky_deck_sparks_create_runs)
{
    smoke_boot();
    sky_deck_sparks_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 1.0F, 1);
    smoke_frames(60);
}
