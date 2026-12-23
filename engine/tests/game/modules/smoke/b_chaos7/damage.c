/* modules/b_chaos7/damage.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/damage.c"

#include "src/smoke/smoke.h"

TEST(chaos7_damage_drop_start_runs)
{
    smoke_run(chaos7_damage_drop_start, 60);
}

TEST(chaos7_damage_bursts_step_runs)
{
    smoke_run(chaos7_damage_bursts_step, 60);
}

TEST(chaos7_mist_start_runs)
{
    fault_zeros = 1;
    smoke_run(chaos7_mist_start, 60);
}

TEST(chaos7_mist_fade_runs)
{
    smoke_run(chaos7_mist_fade, 60);
}

TEST(chaos7_damage_ripple_start_runs)
{
    fault_zeros = 1;
    smoke_run(chaos7_damage_ripple_start, 60);
}
