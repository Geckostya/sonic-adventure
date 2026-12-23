/* modules/stg09/emerald.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/emerald.c"

#include "src/smoke/smoke.h"

TEST(casino_emerald_step_runs)
{
    smoke_run(casino_emerald_step, 60);
}
