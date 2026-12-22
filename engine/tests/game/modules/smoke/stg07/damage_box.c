/* modules/stg07/damage_box.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/damage_box.c"

#include "src/smoke/smoke.h"

TEST(damage_box_step_runs)
{
    smoke_run(damage_box_step, 60);
}

TEST(no_damage_box_step_runs)
{
    smoke_run(no_damage_box_step, 60);
}

TEST(ukiuki_step_runs)
{
    smoke_run(ukiuki_step, 60);
}
