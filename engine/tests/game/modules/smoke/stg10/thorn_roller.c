/* modules/stg10/thorn_roller.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/thorn_roller.c"

#include "src/smoke/smoke.h"

TEST(thorn_roller_step_runs)
{
    smoke_run(thorn_roller_step, 60);
}
