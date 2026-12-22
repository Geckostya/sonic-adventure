/* modules/b_chaos7/death.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/death.c"

#include "src/smoke/smoke.h"

TEST(chaos7_death_1_start_runs)
{
    fault_zeros = 1;
    smoke_run(chaos7_death_1_start, 60);
}

TEST(chaos7_death_2_start_runs)
{
    fault_zeros = 1;
    smoke_run(chaos7_death_2_start, 60);
}

TEST(chaos7_death_3_start_runs)
{
    fault_zeros = 1;
    smoke_run(chaos7_death_3_start, 60);
}
