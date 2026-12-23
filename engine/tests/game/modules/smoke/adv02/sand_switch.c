/* modules/adv02/sand_switch.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/sand_switch.c"

#include "src/smoke/smoke.h"

TEST(sand_switch_step_runs)
{
    smoke_run(sand_switch_step, 60);
}

TEST(sand_switch_flag_runs)
{
    smoke_boot();
    sand_switch_flag();
    smoke_frames(60);
}
