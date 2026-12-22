/* modules/stg09/sign_s.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/sign_s.c"

#include "src/smoke/smoke.h"

TEST(sign_s_step_runs)
{
    smoke_run(sign_s_step, 60);
}
