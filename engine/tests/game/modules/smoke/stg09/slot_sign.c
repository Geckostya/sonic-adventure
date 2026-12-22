/* modules/stg09/slot_sign.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/slot_sign.c"

#include "src/smoke/smoke.h"

TEST(slot_sign_step_runs)
{
    smoke_run(slot_sign_step, 60);
}
