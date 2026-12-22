/* modules/stg08/snow_trail.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/snow_trail.c"

#include "src/smoke/smoke.h"

TEST(icecap_trail_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    icecap_trail_create(0);
    smoke_frames(60);
}

TEST(icecap_snow_emitter_create_runs)
{
    smoke_run(icecap_snow_emitter_create, 60);
}

TEST(icecap_board_spray_runs)
{
    smoke_boot();
    icecap_board_spray(0);
    smoke_frames(60);
}
