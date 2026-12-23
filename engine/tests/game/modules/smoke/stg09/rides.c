/* modules/stg09/rides.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/rides.c"

#include "src/smoke/smoke.h"

TEST(ride_step_runs)
{
    smoke_run(ride_step, 60);
}
