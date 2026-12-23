/* modules/stg12/box_switch.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/box_switch.c"

#include "src/smoke/smoke.h"

TEST(box_switch_step_runs)
{
    smoke_run(box_switch_step, 60);
}

TEST(box_switch_reset_runs)
{
    smoke_boot();
    box_switch_reset();
    smoke_frames(60);
}

TEST(box_switch_is_on_runs)
{
    smoke_boot();
    box_switch_is_on(0);
    smoke_frames(60);
}
