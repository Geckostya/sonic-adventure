/* modules/b_chaos2/light.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos2/light.c"

#include "src/smoke/smoke.h"

TEST(chaos2_light_step_runs)
{
    smoke_run(chaos2_light_step, 60);
}
