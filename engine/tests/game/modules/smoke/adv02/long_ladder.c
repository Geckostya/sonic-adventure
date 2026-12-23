/* modules/adv02/long_ladder.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/long_ladder.c"

#include "src/smoke/smoke.h"

TEST(long_ladder_step_runs)
{
    smoke_run(long_ladder_step, 60);
}
