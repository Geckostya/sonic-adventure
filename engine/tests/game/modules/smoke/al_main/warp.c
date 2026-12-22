/* modules/al_main/warp.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/warp.c"

#include "src/smoke/smoke.h"

TEST(warp_mark_visit_check_open_runs)
{
    smoke_boot();
    warp_mark_visit_check_open(0);
    smoke_frames(60);
}

TEST(warp_station_square_init_runs)
{
    smoke_run(warp_station_square_init, 60);
}

TEST(warp_egg_carrier_init_runs)
{
    smoke_run(warp_egg_carrier_init, 60);
}

TEST(warp_mystic_ruins_init_runs)
{
    smoke_run(warp_mystic_ruins_init, 60);
}

TEST(warp_egg_init_runs)
{
    smoke_run(warp_egg_init, 60);
}
