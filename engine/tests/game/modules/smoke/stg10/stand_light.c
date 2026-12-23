/* modules/stg10/stand_light.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/stand_light.c"

#include "src/smoke/smoke.h"

TEST(stand_light_step_runs)
{
    fault_zeros = 1;
    smoke_run(stand_light_step, 60);
}
