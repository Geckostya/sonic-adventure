/* modules/stg10/spin_tube_small.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/spin_tube_small.c"

#include "src/smoke/smoke.h"

TEST(spin_tube_small_step_runs)
{
    smoke_run(spin_tube_small_step, 60);
}
