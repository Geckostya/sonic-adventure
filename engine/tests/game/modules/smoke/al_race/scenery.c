/* modules/al_race/scenery.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/scenery.c"

#include "src/smoke/smoke.h"

TEST(scenery_create_runs)
{
    smoke_boot();
    scenery_create();
    smoke_frames(60);
}

TEST(scenery_destroy_runs)
{
    smoke_boot();
    scenery_destroy();
    smoke_frames(60);
}

TEST(scenery_add_runs)
{
    smoke_boot();
    scenery_add((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(scenery_place_runs)
{
    smoke_boot();
    scenery_place(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
