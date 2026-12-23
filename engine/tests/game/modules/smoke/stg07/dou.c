/* modules/stg07/dou.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/dou.c"

#include "src/smoke/smoke.h"

TEST(dou_1_step_runs)
{
    smoke_run(dou_1_step, 60);
}

TEST(dou_2_step_runs)
{
    smoke_run(dou_2_step, 60);
}
