/* modules/adv03/tree.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/tree.c"

#include "src/smoke/smoke.h"

TEST(tree_step_runs)
{
    smoke_run(tree_step, 60);
}
