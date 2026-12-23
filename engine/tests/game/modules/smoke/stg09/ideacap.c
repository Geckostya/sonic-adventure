/* modules/stg09/ideacap.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/ideacap.c"

#include "src/smoke/smoke.h"

TEST(ideacap_step_runs)
{
    smoke_run(ideacap_step, 60);
}
