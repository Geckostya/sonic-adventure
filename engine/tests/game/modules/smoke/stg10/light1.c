/* modules/stg10/light1.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/light1.c"

#include "src/smoke/smoke.h"

TEST(light1_step_runs)
{
    smoke_run(light1_step, 60);
}
