/* modules/stg05/prisoner.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/prisoner.c"

#include "src/smoke/smoke.h"

TEST(prisoner_b_step_runs)
{
    smoke_run(prisoner_b_step, 60);
}

TEST(prisoner_r_step_runs)
{
    smoke_run(prisoner_r_step, 60);
}

TEST(prisoner_g_step_runs)
{
    smoke_run(prisoner_g_step, 60);
}
