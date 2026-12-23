/* modules/stg09/neon_sign.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/neon_sign.c"

#include "src/smoke/smoke.h"

TEST(neon_sign_step_runs)
{
    smoke_run(neon_sign_step, 60);
}
