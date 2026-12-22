/* modules/adv03/fall_tree.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/fall_tree.c"

#include "src/smoke/smoke.h"

TEST(fall_tree_step_runs)
{
    smoke_run(fall_tree_step, 60);
}
