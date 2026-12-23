/* modules/stg02/wind_path.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/wind_path.c"

#include "src/smoke/smoke.h"

TEST(windy_wind_path_step_runs)
{
    fault_zeros = 1;
    smoke_run(windy_wind_path_step, 60);
}

TEST(windy_spin_path_step_runs)
{
    fault_zeros = 1;
    smoke_run(windy_spin_path_step, 60);
}
