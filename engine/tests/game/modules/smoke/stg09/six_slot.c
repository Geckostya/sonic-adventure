/* modules/stg09/six_slot.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/six_slot.c"

#include "src/smoke/smoke.h"

TEST(six_slot_step_runs)
{
    smoke_run(six_slot_step, 60);
}
