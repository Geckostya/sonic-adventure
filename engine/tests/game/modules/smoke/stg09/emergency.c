/* modules/stg09/emergency.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/emergency.c"

#include "src/smoke/smoke.h"

TEST(emergency_step_runs)
{
    smoke_run(emergency_step, 60);
}
