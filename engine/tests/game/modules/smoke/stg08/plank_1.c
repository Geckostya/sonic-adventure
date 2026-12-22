/* modules/stg08/plank_1.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/plank_1.c"

#include "src/smoke/smoke.h"

TEST(plank_1_step_runs)
{
    smoke_run(plank_1_step, 60);
}
