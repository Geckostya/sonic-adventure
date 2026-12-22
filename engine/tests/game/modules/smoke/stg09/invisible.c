/* modules/stg09/invisible.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/invisible.c"

#include "src/smoke/smoke.h"

TEST(invisible_rectangle2_step_runs)
{
    smoke_run(invisible_rectangle2_step, 60);
}

TEST(invisible_cylinder2_step_runs)
{
    smoke_run(invisible_cylinder2_step, 60);
}

TEST(invisible_capsule_step_runs)
{
    smoke_run(invisible_capsule_step, 60);
}
