/* modules/stg01/guillotine.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/guillotine.c"

#include "src/smoke/smoke.h"

TEST(guillotine_step_runs)
{
    smoke_run(guillotine_step, 60);
}
