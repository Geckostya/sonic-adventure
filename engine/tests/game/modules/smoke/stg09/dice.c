/* modules/stg09/dice.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/dice.c"

#include "src/smoke/smoke.h"

TEST(dice_step_runs)
{
    smoke_run(dice_step, 60);
}
