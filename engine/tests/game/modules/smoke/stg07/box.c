/* modules/stg07/box.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/box.c"

#include "src/smoke/smoke.h"

TEST(box_step_runs)
{
    smoke_run(box_step, 60);
}
