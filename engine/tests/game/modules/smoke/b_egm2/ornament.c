/* modules/b_egm2/ornament.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/ornament.c"

#include "src/smoke/smoke.h"

TEST(tree_attr_or_runs)
{
    fault_zeros = 1;
    smoke_boot();
    tree_attr_or((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(ornament_step_runs)
{
    fault_zeros = 1;
    smoke_run(ornament_step, 60);
}
