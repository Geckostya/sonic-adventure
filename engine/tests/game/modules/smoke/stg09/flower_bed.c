/* modules/stg09/flower_bed.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/flower_bed.c"

#include "src/smoke/smoke.h"

TEST(flower_bed_large_step_runs)
{
    smoke_run(flower_bed_large_step, 60);
}

TEST(flower_bed_medium_step_runs)
{
    smoke_run(flower_bed_medium_step, 60);
}
