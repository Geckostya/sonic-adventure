/* modules/stg10/egg_sign.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/egg_sign.c"

#include "src/smoke/smoke.h"

TEST(egg_sign_step_runs)
{
    fault_zeros = 1;
    smoke_run(egg_sign_step, 60);
}
