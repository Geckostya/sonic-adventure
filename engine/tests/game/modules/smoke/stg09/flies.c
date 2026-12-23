/* modules/stg09/flies.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/flies.c"

#include "src/smoke/smoke.h"

TEST(flies_step_runs)
{
    smoke_run(flies_step, 60);
}
