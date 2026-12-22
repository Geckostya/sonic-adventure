/* modules/stg04/corner_light.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/corner_light.c"

#include "src/smoke/smoke.h"

TEST(corner_light_step_runs)
{
    smoke_run(corner_light_step, 60);
}
