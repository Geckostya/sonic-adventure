/* modules/minicart/race.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/race.c"

#include "src/smoke/smoke.h"

TEST(cart_race_create_runs)
{
    smoke_boot();
    cart_race_create();
    smoke_frames(60);
}

TEST(cart_race_kill_runs)
{
    smoke_boot();
    cart_race_kill();
    smoke_frames(60);
}

TEST(cart_race_destroy_runs)
{
    smoke_boot();
    cart_race_destroy();
    smoke_frames(60);
}

TEST(cart_race_create_child_runs)
{
    smoke_boot();
    cart_race_create_child((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(cart_race_reset_runs)
{
    smoke_boot();
    cart_race_reset();
    smoke_frames(60);
}

TEST(cart_race_start_lights_runs)
{
    smoke_boot();
    cart_race_start_lights();
    smoke_frames(60);
}

TEST(cart_race_mode_runs)
{
    smoke_boot();
    cart_race_mode();
    smoke_frames(60);
}

TEST(cart_race_dial_runs)
{
    smoke_boot();
    cart_race_dial();
    smoke_frames(60);
}

TEST(race_enter_zone_runs)
{
    smoke_boot();
    race_enter_zone(0);
    smoke_frames(60);
}
