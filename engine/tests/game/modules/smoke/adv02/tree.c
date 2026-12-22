/* modules/adv02/tree.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/tree.c"

#include "src/smoke/smoke.h"

TEST(mystic_ruins_tree_step_runs)
{
    smoke_run(mystic_ruins_tree_step, 60);
}
