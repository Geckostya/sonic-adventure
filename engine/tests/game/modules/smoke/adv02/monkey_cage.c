/* modules/adv02/monkey_cage.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/monkey_cage.c"

#include "src/smoke/smoke.h"

TEST(monkey_cage_step_runs)
{
    fault_zeros = 1;
    smoke_run(monkey_cage_step, 60);
}

TEST(monkey_cage_set_flag_runs)
{
    smoke_boot();
    monkey_cage_set_flag(0, 0);
    smoke_frames(60);
}

TEST(monkey_cage_flag_runs)
{
    smoke_boot();
    monkey_cage_flag(0);
    smoke_frames(60);
}
