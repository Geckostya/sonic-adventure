/* modules/stg08/icicle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/icicle.c"

#include "src/smoke/smoke.h"

TEST(icicle_step_runs)
{
    smoke_run(icicle_step, 60);
}
