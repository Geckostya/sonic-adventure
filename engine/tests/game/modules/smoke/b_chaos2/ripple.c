/* modules/b_chaos2/ripple.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos2/ripple.c"

#include "src/smoke/smoke.h"

TEST(chaos2_ripple_step_runs)
{
    smoke_run(chaos2_ripple_step, 60);
}
