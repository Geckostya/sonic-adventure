/* modules/stg06/shots.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/shots.c"

#include "src/smoke/smoke.h"

TEST(shots_init_runs)
{
    smoke_run(shots_init, 60);
}

TEST(shot_free_runs)
{
    fault_zeros = 1;
    smoke_boot();
    shot_free(heap_calloc(1, 0x4000));
    smoke_frames(60);
}

TEST(shots_destroy_runs)
{
    smoke_run(shots_destroy, 60);
}

TEST(shots_draw_runs)
{
    smoke_run(shots_draw, 60);
}

TEST(shots_step_runs)
{
    fault_zeros = 1;
    smoke_run(shots_step, 60);
}

TEST(sky_deck_shot_fire_runs)
{
    smoke_boot();
    sky_deck_shot_fire((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
