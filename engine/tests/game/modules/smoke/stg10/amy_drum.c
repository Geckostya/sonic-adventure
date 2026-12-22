/* modules/stg10/amy_drum.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/amy_drum.c"

#include "src/smoke/smoke.h"

TEST(final_amy_drum_step_runs)
{
    smoke_run(final_amy_drum_step, 60);
}
