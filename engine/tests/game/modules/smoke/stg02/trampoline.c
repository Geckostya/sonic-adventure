/* modules/stg02/trampoline.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/trampoline.c"

#include "src/smoke/smoke.h"

TEST(windy_trampoline_step_runs)
{
    smoke_run(windy_trampoline_step, 60);
}
