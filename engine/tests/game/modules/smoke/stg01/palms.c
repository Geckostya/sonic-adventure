/* modules/stg01/palms.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/palms.c"

#include "src/smoke/smoke.h"

TEST(beach_palm_0_step_runs)
{
    smoke_run(beach_palm_0_step, 60);
}

TEST(beach_palm_1_step_runs)
{
    smoke_run(beach_palm_1_step, 60);
}

TEST(beach_palm_2_step_runs)
{
    smoke_run(beach_palm_2_step, 60);
}

TEST(beach_palm_3_step_runs)
{
    smoke_run(beach_palm_3_step, 60);
}
