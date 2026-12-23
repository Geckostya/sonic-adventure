/* modules/stg01/school.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/school.c"

#include "src/smoke/smoke.h"

TEST(beach_school_step_runs)
{
    smoke_run(beach_school_step, 60);
}
