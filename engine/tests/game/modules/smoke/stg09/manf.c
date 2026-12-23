/* modules/stg09/manf.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/manf.c"

#include "src/smoke/smoke.h"

TEST(manf_step_runs)
{
    smoke_run(manf_step, 60);
}
