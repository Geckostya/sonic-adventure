/* modules/stg05/trees.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/trees.c"

#include "src/smoke/smoke.h"

TEST(mountain_tree_1_step_runs)
{
    smoke_run(mountain_tree_1_step, 60);
}

TEST(mountain_tree_2_step_runs)
{
    smoke_run(mountain_tree_2_step, 60);
}
