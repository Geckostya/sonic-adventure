/* modules/stg03/coaster.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg03/coaster.c"

#include "src/smoke/smoke.h"

TEST(twinkle_coaster_step_runs)
{
    smoke_run(twinkle_coaster_step, 60);
}
