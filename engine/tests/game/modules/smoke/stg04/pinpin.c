/* modules/stg04/pinpin.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/pinpin.c"

#include "src/smoke/smoke.h"

TEST(pinpin_step_runs)
{
    smoke_run(pinpin_step, 60);
}
