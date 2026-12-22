/* modules/stg10/light2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/light2.c"

#include "src/smoke/smoke.h"

TEST(light2_step_runs)
{
    smoke_run(light2_step, 60);
}
