/* modules/stg05/rubble.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/rubble.c"

#include "src/smoke/smoke.h"

TEST(rubble_step_runs)
{
    fault_zeros = 1;
    smoke_run(rubble_step, 60);
}

TEST(rubble_b_step_runs)
{
    fault_zeros = 1;
    smoke_run(rubble_b_step, 60);
}

TEST(pole_step_runs)
{
    fault_zeros = 1;
    smoke_run(pole_step, 60);
}
