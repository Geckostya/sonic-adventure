/* modules/stg08/snowman.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/snowman.c"

#include "src/smoke/smoke.h"

TEST(snowman_step_runs)
{
    fault_zeros = 1;
    smoke_run(snowman_step, 60);
}
