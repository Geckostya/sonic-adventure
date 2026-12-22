/* modules/stg10/drum.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/drum.c"

#include "src/smoke/smoke.h"

TEST(final_drum_step_runs)
{
    smoke_run(final_drum_step, 60);
}
