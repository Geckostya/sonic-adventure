/* modules/stg09/light_r.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/light_r.c"

#include "src/smoke/smoke.h"

TEST(light_r_step_runs)
{
    smoke_run(light_r_step, 60);
}
