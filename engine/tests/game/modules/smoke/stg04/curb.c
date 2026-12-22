/* modules/stg04/curb.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/curb.c"

#include "src/smoke/smoke.h"

TEST(curb_step_runs)
{
    smoke_run(curb_step, 60);
}
