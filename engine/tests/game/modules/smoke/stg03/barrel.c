/* modules/stg03/barrel.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg03/barrel.c"

#include "src/smoke/smoke.h"

TEST(barrel_step_runs)
{
    smoke_run(barrel_step, 60);
}
