/* modules/b_chaos2/trail.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos2/trail.c"

#include "src/smoke/smoke.h"

TEST(chaos2_trail_step_runs)
{
    smoke_run(chaos2_trail_step, 60);
}
