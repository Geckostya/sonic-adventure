/* modules/stg10/color_door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/color_door.c"

#include "src/smoke/smoke.h"

TEST(color_door_step_runs)
{
    fault_zeros = 1;
    smoke_run(color_door_step, 60);
}

TEST(color_door2_step_runs)
{
    fault_zeros = 1;
    smoke_run(color_door2_step, 60);
}

TEST(fake_amy_step_runs)
{
    smoke_run(fake_amy_step, 60);
}

TEST(color_door_pick_runs)
{
    smoke_boot();
    color_door_pick();
    smoke_frames(60);
}
