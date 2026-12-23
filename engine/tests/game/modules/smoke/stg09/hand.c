/* modules/stg09/hand.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/hand.c"

#include "src/smoke/smoke.h"

TEST(hand_step_runs)
{
    smoke_run(hand_step, 60);
}
