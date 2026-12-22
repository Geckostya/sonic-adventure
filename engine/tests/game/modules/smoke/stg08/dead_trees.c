/* modules/stg08/dead_trees.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/dead_trees.c"

#include "src/smoke/smoke.h"

TEST(dead_tree_1_step_runs)
{
    smoke_run(dead_tree_1_step, 60);
}

TEST(dead_tree_2_step_runs)
{
    smoke_run(dead_tree_2_step, 60);
}

TEST(dead_tree_3_step_runs)
{
    smoke_run(dead_tree_3_step, 60);
}
