/* modules/stg09/six_slot2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/six_slot2.c"

#include "src/smoke/smoke.h"

TEST(six_slot2_step_runs)
{
    smoke_run(six_slot2_step, 60);
}
