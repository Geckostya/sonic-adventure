/* modules/stg06/shards.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/shards.c"

#include "src/smoke/smoke.h"

TEST(shards_init_runs)
{
    fault_zeros = 1;
    smoke_run(shards_init, 60);
}

TEST(shards_destroy_runs)
{
    fault_zeros = 1;
    smoke_run(shards_destroy, 60);
}

TEST(shards_step_runs)
{
    fault_zeros = 1;
    smoke_run(shards_step, 60);
}

TEST(shards_draw_runs)
{
    fault_zeros = 1;
    smoke_run(shards_draw, 60);
}

TEST(sky_deck_shards_create_runs)
{
    smoke_boot();
    sky_deck_shards_create((void *)&smoke_zeros, 1.0F, 1.0F, 1, 0);
    smoke_frames(60);
}
