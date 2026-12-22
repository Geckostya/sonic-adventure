/* modules/stg02/bridge.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/bridge.c"

#include "src/smoke/smoke.h"

TEST(windy_bridge_start_runs)
{
    smoke_run(windy_bridge_start, 60);
}

TEST(windy_bridge_piece_start_runs)
{
    fault_zeros = 1;
    smoke_run(windy_bridge_piece_start, 60);
}

TEST(windy_bridge_break_at_runs)
{
    smoke_boot();
    windy_bridge_break_at((void *)&smoke_zeros, 0, smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(windy_bridge_debris_step_runs)
{
    smoke_run(windy_bridge_debris_step, 60);
}
