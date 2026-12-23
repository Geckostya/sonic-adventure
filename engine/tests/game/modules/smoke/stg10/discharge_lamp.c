/* modules/stg10/discharge_lamp.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/discharge_lamp.c"

#include "src/smoke/smoke.h"

TEST(discharge_lamp_step_runs)
{
    fault_zeros = 1;
    smoke_run(discharge_lamp_step, 60);
}
