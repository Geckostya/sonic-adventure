/* modules/stg09/roll_prize.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/roll_prize.c"

#include "src/smoke/smoke.h"

TEST(roll_prize_step_runs)
{
    smoke_run(roll_prize_step, 60);
}
