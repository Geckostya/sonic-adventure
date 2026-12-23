/* modules/stg05/lid.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg05/lid.c"

#include "src/smoke/smoke.h"

TEST(lid_step_runs)
{
    smoke_run(lid_step, 60);
}
