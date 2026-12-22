/* modules/stg08/snowfall.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/snowfall.c"

#include "src/smoke/smoke.h"

TEST(snowfall_step_runs)
{
    smoke_run(snowfall_step, 60);
}
