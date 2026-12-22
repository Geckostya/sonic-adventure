/* modules/stg06/targets.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/targets.c"

#include "src/smoke/smoke.h"

TEST(fun_0c9185d2_runs)
{
    smoke_boot();
    fun_0c9185d2();
    smoke_frames(60);
}

TEST(sky_deck_target_add_runs)
{
    smoke_boot();
    sky_deck_target_add(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(sky_deck_target_remove_runs)
{
    smoke_boot();
    sky_deck_target_remove((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sky_deck_target_find_stood_on_runs)
{
    smoke_boot();
    sky_deck_target_find_stood_on(0);
    smoke_frames(60);
}

TEST(sky_deck_target_find_stood_on_in_runs)
{
    smoke_boot();
    sky_deck_target_find_stood_on_in(0);
    smoke_frames(60);
}

TEST(sky_deck_target_find_nearest_runs)
{
    smoke_boot();
    sky_deck_target_find_nearest(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sky_deck_target_find_lowest_below_runs)
{
    smoke_boot();
    sky_deck_target_find_lowest_below(0, (void *)&smoke_zeros, 0, 1.0F);
    smoke_frames(60);
}

TEST(sky_deck_target_find_runs)
{
    smoke_boot();
    sky_deck_target_find(0, (void *)&smoke_zeros, 1.0F, 0, 1.0F);
    smoke_frames(60);
}

TEST(sky_deck_target_find_masked_runs)
{
    smoke_boot();
    sky_deck_target_find_masked(0, (void *)&smoke_zeros, 1.0F, 1.0F, 0, 0);
    smoke_frames(60);
}

TEST(sky_deck_target_find_id_masked_runs)
{
    smoke_boot();
    sky_deck_target_find_id_masked(0, 0, 0, 0);
    smoke_frames(60);
}

TEST(sky_deck_target_find_id_runs)
{
    smoke_boot();
    sky_deck_target_find_id(0, 0, 0);
    smoke_frames(60);
}

TEST(sky_deck_sequence_add_runs)
{
    smoke_boot();
    sky_deck_sequence_add((void *)smoke_noop, (void *)&smoke_zeros);
    smoke_frames(60);
}
