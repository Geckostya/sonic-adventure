/* modules/b_chaos6/defense.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/defense.c"

#include "src/smoke/smoke.h"

TEST(chaos6_defense_step_runs)
{
    fault_zeros = 1;
    smoke_run(chaos6_defense_step, 60);
}
