/* modules/b_chaos0/pole.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos0/pole.c"

#include "src/smoke/smoke.h"

TEST(chaos0_pole_step_runs)
{
    smoke_run(chaos0_pole_step, 60);
}
