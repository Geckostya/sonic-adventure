/* modules/b_chaos0/helicopter.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos0/helicopter.c"

#include "src/smoke/smoke.h"

TEST(chaos0_helicopter_step_runs)
{
    smoke_run(chaos0_helicopter_step, 60);
}
