/* modules/stg12/box_hole.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/box_hole.c"

#include "src/smoke/smoke.h"

TEST(box_hole_step_runs)
{
    fault_zeros = 1;
    smoke_run(box_hole_step, 60);
}
