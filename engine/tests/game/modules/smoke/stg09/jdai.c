/* modules/stg09/jdai.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/jdai.c"

#include "src/smoke/smoke.h"

TEST(jdai_left_step_runs)
{
    smoke_run(jdai_left_step, 60);
}

TEST(jdai_right_step_runs)
{
    smoke_run(jdai_right_step, 60);
}
