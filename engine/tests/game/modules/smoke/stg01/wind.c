/* modules/stg01/wind.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/wind.c"

#include "src/smoke/smoke.h"

TEST(beach_wind_step_runs)
{
    smoke_run(beach_wind_step, 60);
}
