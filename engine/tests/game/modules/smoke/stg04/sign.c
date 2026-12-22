/* modules/stg04/sign.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/sign.c"

#include "src/smoke/smoke.h"

TEST(highway_sign_step_runs)
{
    smoke_run(highway_sign_step, 60);
}
