/* modules/stg02/emerald.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/emerald.c"

#include "src/smoke/smoke.h"

TEST(windy_emerald_step_runs)
{
    smoke_run(windy_emerald_step, 60);
}
