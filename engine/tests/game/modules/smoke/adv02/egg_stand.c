/* modules/adv02/egg_stand.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/egg_stand.c"

#include "src/smoke/smoke.h"

TEST(egg_stand_step_runs)
{
    fault_zeros = 1;
    smoke_run(egg_stand_step, 60);
}

TEST(egg_stand_set_floated_runs)
{
    smoke_boot();
    egg_stand_set_floated(0);
    smoke_frames(60);
}

TEST(egg_stand_floated_runs)
{
    smoke_boot();
    egg_stand_floated();
    smoke_frames(60);
}
