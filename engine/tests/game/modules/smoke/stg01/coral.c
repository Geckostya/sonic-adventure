/* modules/stg01/coral.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/coral.c"

#include "src/smoke/smoke.h"

TEST(coral_a_step_runs)
{
    smoke_run(coral_a_step, 60);
}

TEST(coral_b_step_runs)
{
    smoke_run(coral_b_step, 60);
}
