/* modules/stg09/hook.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/hook.c"

#include "src/smoke/smoke.h"

TEST(hook_step_runs)
{
    smoke_run(hook_step, 60);
}
