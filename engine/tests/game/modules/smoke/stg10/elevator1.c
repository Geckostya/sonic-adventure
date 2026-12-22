/* modules/stg10/elevator1.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/elevator1.c"

#include "src/smoke/smoke.h"

TEST(elevator1_step_runs)
{
    smoke_run(elevator1_step, 60);
}
