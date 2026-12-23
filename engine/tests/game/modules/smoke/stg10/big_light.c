/* modules/stg10/big_light.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/big_light.c"

#include "src/smoke/smoke.h"

TEST(big_light_step_runs)
{
    smoke_run(big_light_step, 60);
}
