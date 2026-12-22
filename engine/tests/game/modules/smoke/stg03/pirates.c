/* modules/stg03/pirates.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg03/pirates.c"

#include "src/smoke/smoke.h"

TEST(pirates_step_runs)
{
    fault_zeros = 1;
    smoke_run(pirates_step, 60);
}
