/* modules/stg10/elevator2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/elevator2.c"

#include "src/smoke/smoke.h"

TEST(elevator2_step_runs)
{
    smoke_run(elevator2_step, 60);
}
