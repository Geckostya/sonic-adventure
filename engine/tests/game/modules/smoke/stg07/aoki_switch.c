/* modules/stg07/aoki_switch.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/aoki_switch.c"

#include "src/smoke/smoke.h"

TEST(aoki_switch_step_runs)
{
    smoke_run(aoki_switch_step, 60);
}
