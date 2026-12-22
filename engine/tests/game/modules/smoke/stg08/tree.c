/* modules/stg08/tree.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/tree.c"

#include "src/smoke/smoke.h"

TEST(icecap_tree_step_runs)
{
    smoke_run(icecap_tree_step, 60);
}
