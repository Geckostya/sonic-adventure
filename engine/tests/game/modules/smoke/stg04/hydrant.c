/* modules/stg04/hydrant.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/hydrant.c"

#include "src/smoke/smoke.h"

TEST(hydrant_step_runs)
{
    smoke_run(hydrant_step, 60);
}
